#!/usr/bin/env python3

"""
Collects, from the per-shard regression artifacts, only the tests whose logs would show up as modified
(or new) in git once extracted over the golden logs, and packs them into one archive laid out exactly
like a shard artifact, so extract.py/extract_all.py read it unchanged:

  <output-name>.tar.gz
    <output-name>/<test_id>.tar.gz    (copied byte for byte from the shard archive)

Upload it as an artifact named <output-name> (the downloaded zip is then <output-name>.zip, holding
<output-name>.tar.gz, which is what extract.py expects). <output-name> must start with 'Regression_'
for extract_all.py to pick it up.

The golden logs need not be checked out: a fresh log is modified when its git blob id differs from the
one recorded in HEAD's tree (git ls-tree), which is what git status compares after extraction. Two
differences from a local extract + git status:
- extract.py (with its default --skip-noise) rewrites a log whose events only moved to the golden's
  order, so git does not report it; here such a log counts as modified. The archive is a superset.
- The blob id is computed from the raw log bytes. That matches git as long as no .gitattributes filter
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


def _collect_one(args):
  """Scans one shard archive. Writes the tests with a modified or new log to an uncompressed part
  file, renamed under <output_name>/, and returns the changed log paths."""
  zip_filepath, shard, output_name, part_filepath, test_dirname, golden_blob_ids = args
  archive_name = Path(zip_filepath).stem

  changes = []
  test_count = 0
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
      test_changes = []
      with tarfile.open(fileobj=io.BytesIO(test_archive_data), mode='r:*') as test_archive_strm:
        test_archive_names = set(test_archive_strm.getnames())
        for platform_id in _platform_ids:
          src_filepath = f'{test_name}/{test_name}{platform_id}.log'
          if src_filepath not in test_archive_names:
            continue

          log_data = test_archive_strm.extractfile(src_filepath).read()  # pyright: ignore[reportOptionalMemberAccess]
          golden_path = f'{test_dirname}/{test_id}/{test_name}{platform_id}.log'
          golden_blob_id = golden_blob_ids.get(golden_path)
          if golden_blob_id is None:
            test_changes.append(f'A {golden_path}')
          elif golden_blob_id != _git_blob_id(log_data):
            test_changes.append(f'M {golden_path}')

      if test_changes:
        part_info = tarfile.TarInfo(output_name + test_archive_path[len(archive_name):])
        part_info.size = len(test_archive_data)
        part_info.mtime = test_archive_info.mtime
        part_info.mode = test_archive_info.mode
        part_strm.addfile(part_info, io.BytesIO(test_archive_data))
        changes.extend(test_changes)
        test_count += 1

  return shard, test_count, changes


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
  output_dirpath.mkdir(parents=True, exist_ok=True)

  if (args.jobs is None) or (args.jobs > multiprocessing.cpu_count()):
    args.jobs = multiprocessing.cpu_count()

  golden_blob_ids = _load_golden_blob_ids(Path(args.repo_dirpath), args.test_dirname)
  print(f'Found {len(golden_blob_ids)} files under {args.test_dirname}/ in HEAD.')

  filename_pattern = args.filename_pattern + '.zip'
  params = [
    (input_dirpath / filename_pattern.format(index=i), i, args.output_name,
     output_dirpath / f'{args.output_name}.{i}.part.tar', args.test_dirname, golden_blob_ids)
    for i in range(_max_input_file_count)
    if (input_dirpath / filename_pattern.format(index=i)).exists()
  ]

  if not params:
    raise ValueError('Found no artifacts to scan!')

  if args.jobs <= 1:
    results = [_collect_one(param) for param in params]
  else:
    with multiprocessing.Pool(processes=min(args.jobs, len(params))) as pool:
      results = pool.map(_collect_one, params)

  changes = sorted(change for _, _, shard_changes in results for change in shard_changes)
  test_count = sum(count for _, count, _ in results)
  for shard, count, shard_changes in sorted(results):
    print(f'Shard {shard}: {count} test(s), {len(shard_changes)} log(s) modified or new.')

  # Merge the parts into one archive. The test archives are already compressed; gzip is kept anyway so
  # the layout matches the shard artifacts exactly.
  part_filepaths = [param[3] for param in params]
  output_filepath = output_dirpath / f'{args.output_name}.tar.gz'
  if test_count > 0:
    with tarfile.open(output_filepath, 'w:gz') as output_strm:
      for part_filepath in part_filepaths:
        with tarfile.open(part_filepath, 'r') as part_strm:
          for part_info in part_strm:
            output_strm.addfile(part_info, part_strm.extractfile(part_info))
  for part_filepath in part_filepaths:
    part_filepath.unlink()

  (output_dirpath / 'modified.txt').write_text(''.join(f'{change}\n' for change in changes), encoding='utf-8')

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
