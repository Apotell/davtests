#!/usr/bin/env python3

"""Merges ANTLR prediction caches (SV3_1a.hlan files) into one with hlc -mergeantlrcache.

The inputs are split into --jobs groups, each merged by its own hlc process in parallel; the group
results are then merged into the output. A cache hlc cannot read (e.g. one written by an hlc with a
different grammar) is skipped by hlc with a warning.

Every step is traced with a timestamp, and hlc's own output is streamed as it comes (prefixed with
the group it belongs to), so a merge that stalls shows where.
"""

import argparse
import os
import subprocess
import sys
import tempfile
import threading
import time

from concurrent.futures import ThreadPoolExecutor
from datetime import datetime
from pathlib import Path

_print_lock = threading.Lock()
_start_time = time.monotonic()


def _trace(message: str):
  with _print_lock:
    print(f'[{datetime.now():%H:%M:%S}] [+{time.monotonic() - _start_time:8.1f}s] {message}', flush=True)


def _available_cpus() -> int:
  """CPUs this process may run on (its affinity where the platform has one), at least 1."""
  if hasattr(os, 'sched_getaffinity'):
    return max(1, len(os.sched_getaffinity(0)))
  return max(1, os.cpu_count() or 1)


def _megabytes(byte_count: int) -> str:
  return f'{byte_count / (1024 * 1024):.1f} MB'


def _merge(name: str, hlc_filepath: Path, output_filepath: Path, input_filepaths: list[Path],
           work_dirpath: Path, timeout: float) -> bool:
  work_dirpath.mkdir(parents=True, exist_ok=True)
  input_bytes = sum(filepath.stat().st_size for filepath in input_filepaths)
  _trace(f'[{name}] start: {len(input_filepaths)} input(s), {_megabytes(input_bytes)} -> {output_filepath}')

  args = [str(hlc_filepath), '-mergeantlrcache', output_filepath.as_posix()]
  args += [filepath.as_posix() for filepath in input_filepaths]
  args += ['-o', (work_dirpath / 'out').as_posix()]

  started = time.monotonic()
  process = subprocess.Popen(args, cwd=work_dirpath, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                             text=True, errors='replace', bufsize=1)
  _trace(f'[{name}] pid {process.pid}')

  # A watchdog reports a merge still running every minute, and kills it past the timeout.
  done = threading.Event()

  def _watch():
    while not done.wait(60):
      elapsed = time.monotonic() - started
      _trace(f'[{name}] still running after {elapsed:.0f}s (pid {process.pid})')
      if (timeout > 0) and (elapsed > timeout):
        _trace(f'[{name}] timed out after {elapsed:.0f}s, killing pid {process.pid}')
        process.kill()
        return

  watchdog = threading.Thread(target=_watch, daemon=True)
  watchdog.start()

  assert process.stdout is not None
  for line in process.stdout:
    line = line.rstrip()
    if line:
      _trace(f'[{name}] hlc: {line}')
  returncode = process.wait()
  done.set()
  watchdog.join()

  elapsed = time.monotonic() - started
  output_bytes = output_filepath.stat().st_size if output_filepath.is_file() else 0
  ok = (returncode == 0) and (output_bytes != 0)
  _trace(f'[{name}] {"done" if ok else "FAILED"}: exit code {returncode}, {elapsed:.1f}s, '
         f'output {_megabytes(output_bytes)}')
  return ok


def _main():
  parser = argparse.ArgumentParser(description=__doc__)
  parser.add_argument('--hlc-filepath', dest='hlc_filepath', required=True, type=Path, help='hlc executable')
  parser.add_argument('--input-dirpath', dest='input_dirpath', required=True, type=Path,
                      help='Directory searched (recursively) for *.hlan files')
  parser.add_argument('--output-filepath', dest='output_filepath', required=True, type=Path,
                      help='Merged cache to write')
  parser.add_argument('--base-filepath', dest='base_filepath', default=None, type=Path,
                      help='Cache merged first, ahead of every input, so its states and edges win where they '
                           'disagree (e.g. the cache the inputs were produced with). Optional: ignored when missing.')
  parser.add_argument('--jobs', dest='jobs', default=8, type=int, help='Number of parallel merges')
  parser.add_argument('--timeout', dest='timeout', default=0, type=float,
                      help='Seconds after which one hlc merge is killed (0: never)')
  args = parser.parse_args()

  hlc_filepath = args.hlc_filepath.resolve()
  output_filepath = args.output_filepath.resolve()
  input_filepaths = sorted(args.input_dirpath.resolve().rglob('*.hlan'))
  total_bytes = sum(filepath.stat().st_size for filepath in input_filepaths)
  _trace(f'hlc: {hlc_filepath}')
  _trace(f'Found {len(input_filepaths)} ANTLR cache(s), {_megabytes(total_bytes)}, under {args.input_dirpath}')
  if input_filepaths:
    sizes = sorted(filepath.stat().st_size for filepath in input_filepaths)
    _trace(f'Input sizes: min {_megabytes(sizes[0])}, median {_megabytes(sizes[len(sizes) // 2])}, '
           f'max {_megabytes(sizes[-1])}')

  # The base cache goes first into the final merge only, ahead of the group results.
  base_filepaths = []
  if args.base_filepath is not None:
    base_filepath = args.base_filepath.resolve()
    if base_filepath.is_file():
      base_filepaths = [base_filepath]
      _trace(f'Base cache: {base_filepath}, {_megabytes(base_filepath.stat().st_size)}')
    else:
      _trace(f'Base cache {base_filepath} not found; merging without it')

  if not input_filepaths and not base_filepaths:
    _trace('Nothing to merge')
    return 1

  output_filepath.parent.mkdir(parents=True, exist_ok=True)
  # No more jobs than CPUs (each hlc merge is single threaded and CPU bound), and at least two inputs
  # per group: a group of one only adds a merge.
  cpus = _available_cpus()
  jobs = max(1, min(args.jobs, cpus, len(input_filepaths) // 2))
  _trace(f'Merging with {jobs} job(s) ({cpus} CPU(s), {args.jobs} job(s) asked for)')
  if jobs == 1:
    with tempfile.TemporaryDirectory() as work_dirname:
      ok = _merge('final', hlc_filepath, output_filepath, base_filepaths + input_filepaths, Path(work_dirname),
                  args.timeout)
    _trace('Finished' if ok else 'Failed')
    return 0 if ok else 1

  # Round-robin, so every group gets a similar mix of large and small caches.
  groups = [input_filepaths[i::jobs] for i in range(jobs)]
  with tempfile.TemporaryDirectory() as work_dirname:
    work_dirpath = Path(work_dirname)
    part_filepaths = [work_dirpath / f'part_{i}.hlan' for i in range(jobs)]
    with ThreadPoolExecutor(max_workers=jobs) as executor:
      merged = list(executor.map(
        lambda i: _merge(f'group {i}', hlc_filepath, part_filepaths[i], groups[i], work_dirpath / f'work_{i}',
                         args.timeout),
        range(jobs)))

    parts = [part for part, ok in zip(part_filepaths, merged) if ok]
    _trace(f'{len(parts)} of {jobs} group merge(s) succeeded')
    if not parts and not base_filepaths:
      _trace('Failed')
      return 1
    ok = _merge('final', hlc_filepath, output_filepath, base_filepaths + parts, work_dirpath / 'work_final',
                args.timeout)
    _trace('Finished' if ok else 'Failed')
    return 0 if ok else 1


if __name__ == '__main__':
  sys.exit(_main())
