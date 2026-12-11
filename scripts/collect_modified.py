#!/usr/bin/env python3

"""
Collects, from the per-shard regression artifacts, only the tests whose logs git would report as
modified (or new) once the artifacts are extracted over the golden logs (extract.py log, with its
default --skip-noise), and packs them into one archive laid out like a shard artifact, so
extract.py/extract_all.py read it unchanged:

  <output-name>.tar.gz
    <output-name>/<test_id>.tar.gz    (holding <name>/<name><platform>.log only)

A shard's per-test archive holds the test's whole output directory (design.hldb, caches, ...); only
the logs are kept here, which is all 'extract.py log' reads ('extract.py db' finds no db and skips the
test). Upload the archive as an artifact named <output-name>: the downloaded zip is then
<output-name>.zip, holding <output-name>.tar.gz, which is what extract.py expects. <output-name> must
start with 'Regression_' for extract_all.py to pick it up.

How a log is found modified, without checking out the golden logs (~3 GB):
1. Its git blob id is compared with the golden's, read from HEAD's tree (git ls-tree), which a sparse,
   blobless checkout has. A log with no golden is new.
2. For the logs that differ, only those goldens are fetched, in one request, and the log is put through
   log_compare.reorder_events() against its golden as extract.py does, so a log whose events only came
   out in a different order is not reported, as git would not report it locally. If the goldens cannot
   be fetched, the logs that differ are all kept.
The blob id is computed from the raw log bytes, which matches git as long as no .gitattributes filter
(eol conversion, LFS, ...) applies to the golden logs; the logs are written on Linux with LF endings.
"""

import argparse
import hashlib
import io
import multiprocessing
import os
import subprocess
import sys
import tarfile
import zipfile

from pathlib import Path

from log_compare import reorder_events

_this_filepath = Path(__file__).resolve()
_default_workspace_dirpath = _this_filepath.parent.parent

_platform_ids = ['.linux', '.osx', '.msys', '.win', '']
_max_input_file_count = 8
_max_summary_lines = 100


def _git_blob_id(data: bytes) -> str:
  return hashlib.sha1(b'blob %d\0' % len(data) + data).hexdigest()


def _load_golden_blob_ids(repo_dirpath: Path, test_dirname: str) -> dict[str, str]:
  """Maps every file under <test_dirname> in HEAD to its blob id. Reads trees only, so it works in a
  sparse, blobless checkout."""
  output = subprocess.run(
      ['git', '-C', str(repo_dirpath), 'ls-tree', '-r', '-z', 'HEAD', '--', test_dirname],
      check=True, capture_output=True).stdout
  blob_ids = {}
  for entry in output.split(b'\0'):
    if not entry:
      continue
    meta, path = entry.split(b'\t', 1)
    _, kind, blob_id = meta.split(b' ')
    if kind == b'blob':
      blob_ids[path.decode('utf-8', errors='surrogateescape')] = blob_id.decode()
  return blob_ids


def _load_golden_blobs(repo_dirpath: Path, blob_ids: list[str]) -> dict[str, bytes]:
  """Returns the content of the given blobs, fetching the missing ones from origin first, in one
  request (the same fetch git makes to fill in a blobless clone). Blobs that cannot be read are left
  out."""
  if not blob_ids:
    return {}

  stdin = ''.join(f'{blob_id}\n' for blob_id in blob_ids).encode()
  fetch = subprocess.run(
      ['git', '-C', str(repo_dirpath), '-c', 'fetch.negotiationAlgorithm=noop', 'fetch', 'origin',
       '--no-tags', '--no-write-fetch-head', '--recurse-submodules=no', '--filter=blob:none', '--stdin'],
      input=stdin, capture_output=True)
  if fetch.returncode != 0:
    print(f'warning: fetching {len(blob_ids)} golden log(s) failed:\n{fetch.stderr.decode(errors="replace")}')

  # --batch-check would not fetch anything; --batch with GIT_NO_LAZY_FETCH keeps a blob the fetch above
  # did not get from being fetched one at a time.
  env = dict(os.environ, GIT_NO_LAZY_FETCH='1')
  output = subprocess.run(
      ['git', '-C', str(repo_dirpath), 'cat-file', '--batch'],
      input=stdin, capture_output=True, env=env).stdout

  blobs = {}
  pos = 0
  while pos < len(output):
    eol = output.index(b'\n', pos)
    header = output[pos:eol].split(b' ')
    pos = eol + 1
    if len(header) != 3:  # '<id> missing'
      continue
    size = int(header[2])
    blobs[header[0].decode()] = output[pos:pos + size]
    pos += size + 1
  return blobs


def _collect_one(args):
  """Scans one shard archive. For every test with a log that differs from its golden (or has none),
  writes a logs-only copy of the test's archive, renamed under <output_name>/, to an uncompressed
  part file, and returns per test: its member name and its logs as (status, golden path, golden blob
  id, member name of the log)."""
  zip_filepath, output_name, part_filepath, test_dirname, golden_blob_ids = args
  archive_name = Path(zip_filepath).stem

  candidates = []
  with zipfile.ZipFile(zip_filepath, 'r') as zipfile_strm, \
       zipfile_strm.open(f'{archive_name}.tar.gz') as tarfile_strm, \
       tarfile.open(fileobj=tarfile_strm, mode='r|*') as archive_strm, \
       tarfile.open(part_filepath, 'w') as part_strm:
    # Stream mode ('r|*') reads the outer archive strictly sequentially (see summarize.py).
    for test_archive_info in archive_strm:
      if not test_archive_info.isfile():
        continue

      test_archive_path = test_archive_info.name
      test_id = Path(test_archive_path).with_suffix('').with_suffix('').relative_to(archive_name).as_posix()
      test_name = Path(test_id).name

      test_archive_data = archive_strm.extractfile(test_archive_info).read()  # pyright: ignore[reportOptionalMemberAccess]
      logs = []
      log_changes = []
      with tarfile.open(fileobj=io.BytesIO(test_archive_data), mode='r:*') as test_archive_strm:
        test_archive_names = set(test_archive_strm.getnames())
        for platform_id in _platform_ids:
          log_member_name = f'{test_name}/{test_name}{platform_id}.log'
          if log_member_name not in test_archive_names:
            continue

          log_info = test_archive_strm.getmember(log_member_name)
          log_data = test_archive_strm.extractfile(log_info).read()  # pyright: ignore[reportOptionalMemberAccess]
          logs.append((log_info, log_data))

          golden_path = f'{test_dirname}/{test_id}/{test_name}{platform_id}.log'
          golden_blob_id = golden_blob_ids.get(golden_path)
          if golden_blob_id is None:
            log_changes.append(('A', golden_path, None, log_member_name))
          elif golden_blob_id != _git_blob_id(log_data):
            log_changes.append(('M', golden_path, golden_blob_id, log_member_name))

      if not log_changes:
        continue

      # The test's logs alone, same member names as in the shard archive.
      logs_only = io.BytesIO()
      with tarfile.open(fileobj=logs_only, mode='w:gz', format=tarfile.GNU_FORMAT) as logs_only_strm:
        for log_info, log_data in logs:
          logs_only_strm.addfile(log_info, io.BytesIO(log_data))
      logs_only_data = logs_only.getvalue()

      member_name = output_name + test_archive_path[len(archive_name):]
      part_info = tarfile.TarInfo(member_name)
      part_info.size = len(logs_only_data)
      part_info.mtime = test_archive_info.mtime
      part_info.mode = test_archive_info.mode
      part_strm.addfile(part_info, io.BytesIO(logs_only_data))
      candidates.append((member_name, log_changes, len(test_archive_data), len(logs_only_data)))

  return candidates


def _is_still_modified(log_data: bytes, golden_blob_id: str, golden_blobs: dict[str, bytes]) -> bool:
  """Whether git reports the log as modified after extract.py writes it over its golden, which first
  puts the events both hold back in the golden's order (--skip-noise)."""
  golden_data = golden_blobs.get(golden_blob_id)
  if golden_data is None:
    return True  # Golden not available: keep it.

  golden_text = golden_data.decode('utf-8', errors='surrogateescape')
  log_text = log_data.decode('utf-8', errors='surrogateescape')
  reordered = reorder_events(golden_text, log_text)
  if reordered is None:
    return True  # Nothing to reorder, and the blob ids already differ.
  return _git_blob_id(reordered.encode('utf-8', errors='surrogateescape')) != golden_blob_id


def _main():
  parser = argparse.ArgumentParser()
  parser.add_argument('input_dirpath', type=str, help='Directory holding the shard artifacts')
  parser.add_argument(
      'filename_pattern', type=str,
      help='Shard artifact name with an {index} placeholder, without the .zip extension (as for summarize.py)')
  parser.add_argument(
      '--output-name', dest='output_name', required=True, type=str,
      help='Name of the archive to write (and of the artifact to upload it as); start it with "Regression_"')
  parser.add_argument(
      '--output-dirpath', dest='output_dirpath', required=True, type=str,
      help='Directory to write <output-name>.tar.gz and modified.txt to')
  parser.add_argument(
      '--repo-dirpath', dest='repo_dirpath', required=False, default=str(_default_workspace_dirpath), type=str,
      help='davtests checkout whose HEAD holds the golden logs')
  parser.add_argument(
      '--test-dirname', dest='test_dirname', required=False, default='hlc', type=str,
      help='Directory of the tests (and golden logs), relative to the repository root')
  parser.add_argument(
      '--jobs', nargs='?', required=False, default=multiprocessing.cpu_count(), type=int,
      help='Scan shard archives in parallel, optionally providing max number of concurrent processes.')
  args = parser.parse_args()

  input_dirpath = Path(args.input_dirpath)
  output_dirpath = Path(args.output_dirpath)
  repo_dirpath = Path(args.repo_dirpath)
  output_dirpath.mkdir(parents=True, exist_ok=True)

  if (args.jobs is None) or (args.jobs > multiprocessing.cpu_count()):
    args.jobs = multiprocessing.cpu_count()

  golden_blob_ids = _load_golden_blob_ids(repo_dirpath, args.test_dirname)
  print(f'Found {len(golden_blob_ids)} files under {args.test_dirname}/ in HEAD.')

  filename_pattern = args.filename_pattern + '.zip'
  zip_filepaths = [
    input_dirpath / filename_pattern.format(index=i) for i in range(_max_input_file_count)
    if (input_dirpath / filename_pattern.format(index=i)).exists()
  ]
  if not zip_filepaths:
    raise ValueError('Found no artifacts to scan!')

  part_filepaths = [output_dirpath / f'{args.output_name}.{i}.part.tar' for i in range(len(zip_filepaths))]
  params = [
    (zip_filepath, args.output_name, part_filepath, args.test_dirname, golden_blob_ids)
    for zip_filepath, part_filepath in zip(zip_filepaths, part_filepaths)
  ]

  # Pass 1: the tests whose logs differ from their goldens, logs only.
  if args.jobs <= 1:
    results = [_collect_one(param) for param in params]
  else:
    with multiprocessing.Pool(processes=min(args.jobs, len(params))) as pool:
      results = pool.map(_collect_one, params)

  candidates = {
    member_name: log_changes
    for shard_candidates in results for member_name, log_changes, _, _ in shard_candidates
  }
  for zip_filepath, shard_candidates in zip(zip_filepaths, results):
    print(f'{zip_filepath.name}: {len(shard_candidates)} test(s) with a log that differs from its golden.')

  # Sizes of the shard's per-test archives (the whole output directory) against the logs-only copies.
  sizes = sorted(
      ((full_size, logs_size, member_name)
       for shard_candidates in results for member_name, _, full_size, logs_size in shard_candidates),
      reverse=True)
  print(f'Per-test archives: {sum(s[0] for s in sizes)} bytes in the shards, {sum(s[1] for s in sizes)} bytes logs only.')
  for full_size, logs_size, member_name in sizes[:10]:
    print(f'  {full_size:>12} -> {logs_size:>10}  {member_name}')

  # Pass 2: fetch the goldens of the logs that differ and drop the event-order-only differences, then
  # merge what is left into one archive. The per-test archives are already compressed; gzip is kept
  # anyway so the layout matches the shard artifacts exactly.
  golden_blobs = _load_golden_blobs(
      repo_dirpath,
      sorted({golden_blob_id for log_changes in candidates.values() for status, _, golden_blob_id, _ in log_changes
              if status == 'M'}))

  changes = []
  test_count = 0
  noise_count = 0
  output_filepath = output_dirpath / f'{args.output_name}.tar.gz'
  output_filepath.unlink(missing_ok=True)
  output_strm = None
  try:
    for part_filepath in part_filepaths:
      with tarfile.open(part_filepath, 'r') as part_strm:
        for part_info in part_strm:
          part_data = part_strm.extractfile(part_info).read()  # pyright: ignore[reportOptionalMemberAccess]
          test_changes = []
          with tarfile.open(fileobj=io.BytesIO(part_data), mode='r:gz') as logs_only_strm:
            for status, golden_path, golden_blob_id, log_member_name in candidates[part_info.name]:
              if status == 'A':
                test_changes.append(f'A {golden_path}')
                continue
              log_data = logs_only_strm.extractfile(log_member_name).read()  # pyright: ignore[reportOptionalMemberAccess]
              if _is_still_modified(log_data, golden_blob_id, golden_blobs):
                test_changes.append(f'M {golden_path}')

          if not test_changes:
            noise_count += 1
            continue

          if output_strm is None:
            output_strm = tarfile.open(output_filepath, 'w:gz')
          output_strm.addfile(part_info, io.BytesIO(part_data))
          changes.extend(test_changes)
          test_count += 1
  finally:
    if output_strm is not None:
      output_strm.close()
    for part_filepath in part_filepaths:
      part_filepath.unlink(missing_ok=True)

  changes.sort()
  (output_dirpath / 'modified.txt').write_text(''.join(f'{change}\n' for change in changes), encoding='utf-8')

  print(f'Fetched {len(golden_blobs)} golden log(s); {noise_count} test(s) differ in event order only.')
  print(f'{test_count} test(s), {len(changes)} log(s) modified or new.')
  if test_count > 0:
    print(f'Wrote {output_filepath} ({output_filepath.stat().st_size} bytes).')

  if 'GITHUB_OUTPUT' in os.environ:
    with open(os.environ['GITHUB_OUTPUT'], 'a', encoding='utf-8') as strm:
      strm.write(f'count={test_count}\n')

  if 'GITHUB_STEP_SUMMARY' in os.environ:
    with open(os.environ['GITHUB_STEP_SUMMARY'], 'a', encoding='utf-8') as strm:
      strm.write(f'### Modified logs\n\n{test_count} test(s), {len(changes)} log(s) modified or new')
      if test_count > 0:
        strm.write(f'; artifact `{args.output_name}`')
      strm.write('.\n\n')
      if changes:
        strm.write('```\n')
        strm.writelines(f'{change}\n' for change in changes[:_max_summary_lines])
        if len(changes) > _max_summary_lines:
          strm.write(f'... and {len(changes) - _max_summary_lines} more (see modified.txt)\n')
        strm.write('```\n\n')

  return 0


if __name__ == '__main__':
  sys.exit(_main())
