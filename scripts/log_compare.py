#!/usr/bin/env python3

# Copyright 2020 Apotell
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
# http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

"""
Removes run-to-run noise from a freshly generated hlc log, relative to the log already on disk.

Two kinds of noise are removed (skip_noise() does both):

1. Event order. Events ("[SEV:PPNNNN] ..." blocks with their continuation lines, as split by
   log_parser.iter_log_spans()) may come out in a different order from run to run (-mt). The events
   both logs hold (same text, counting repeats) are put back in the old log's order: the slots of
   the new log that hold them, in file order, are filled with them in the old log's order. An event
   only the new log holds stays in its slot. Event text is compared exactly as written (trailing
   whitespace and '[debug]' lines included).

2. Volatile text in a line (restore_volatile_lines()): the times of the -profile report ("Parsing
   3 ms 1 call(s) 3 ms/call", "Total 14 ms", "Wall-clock total: 22 ms") and the Python version in
   the paths of a traceback (".../Python/3.14.10/x64/lib/python3.14/..."). A line of the new log
   that differs from a line of the old log only there is replaced by the old line.

Every other line of the new log is left as is, so any real difference -- an added, removed or
changed event, a timing line added or removed, a changed call count -- is still there for git
diff to show. Only line endings are normalized.
"""

import argparse
import re
import sys
from collections import Counter, defaultdict, deque
from pathlib import Path

from log_parser import LogEvent, iter_log_spans


def _split_lines(text: str) -> list[str]:
  return text.replace('\r\n', '\n').split('\n')


def _event_spans(lines: list[str]) -> list[tuple[int, int]]:
  return [(start, end) for item, start, end in iter_log_spans(lines) if isinstance(item, LogEvent)]


def reorder_events(old_text: str, new_text: str) -> str | None:
  """Returns new_text with the events it shares with old_text in old_text's order, or None if
  there is nothing to do: no shared events, or they are already in the same order. The returned
  text uses '\\n' line endings."""
  old_lines = _split_lines(old_text)
  new_lines = _split_lines(new_text)
  if old_lines == new_lines:
    return None  # The common case: nothing changed at all.

  old_events = ['\n'.join(old_lines[start:end]) for start, end in _event_spans(old_lines)]
  new_spans = _event_spans(new_lines)
  new_events = ['\n'.join(new_lines[start:end]) for start, end in new_spans]

  # The events both logs hold, counting repeats. Only these are moved; an event only one of the
  # two logs holds stays where the new log has it.
  common = Counter(old_events) & Counter(new_events)
  if not common:
    return None

  # The common events in the old log's order ...
  remaining = Counter(common)
  old_order = []
  for text in old_events:
    if remaining[text] > 0:
      remaining[text] -= 1
      old_order.append(text)

  # ... and the slots of the new log that hold them, in file order.
  remaining = Counter(common)
  slots = []
  for index, text in enumerate(new_events):
    if remaining[text] > 0:
      remaining[text] -= 1
      slots.append(index)

  if [new_events[index] for index in slots] == old_order:
    return None  # Already in the old log's order.

  for index, text in zip(slots, old_order):
    new_events[index] = text

  result = []
  pos = 0
  for (start, end), text in zip(new_spans, new_events):
    result.extend(new_lines[pos:start])
    result.append(text)
    pos = end
  result.extend(new_lines[pos:])
  return '\n'.join(result)


# A line of the -profile report's timings: "  <name>  <n> ms" or "  <name>  <n> ms  <c> call(s)  <n> ms/call".
_PROFILE_TIMING_LINE = re.compile(r'^  \S.*\s\d+ ms(?:\s+\d+ call\(s\)\s+\d+ ms/call)?$')
_PROFILE_WALL_CLOCK_LINE = re.compile(r'^Wall-clock total: \d+ ms$')
# A time, with the padding before it (which depends on its number of digits).
_PROFILE_TIME = re.compile(r'\s+\d+ ms')
# A Python version in a path: "Python/3.14.10", "python3.14".
_PYTHON_VERSION = re.compile(r'(?i)(python[/\\]?)\d+(?:\.\d+)*')


def _volatile_key(line: str) -> str | None:
  """The line with its volatile text masked, or None if it has none."""
  key = line
  if _PROFILE_TIMING_LINE.match(key) or _PROFILE_WALL_CLOCK_LINE.match(key):
    key = _PROFILE_TIME.sub(' # ms', key)
  key = _PYTHON_VERSION.sub(r'\1#', key)
  return key if key != line else None


def restore_volatile_lines(old_text: str, new_text: str) -> str | None:
  """Returns new_text with each line that differs from a line of old_text only in volatile text
  (see the module comment) replaced by that old line, or None if there is no such line. Lines are
  paired by their masked text, in file order; a line the old log holds as is stays. The returned
  text uses '\\n' line endings."""
  old_lines = _split_lines(old_text)
  new_lines = _split_lines(new_text)
  if old_lines == new_lines:
    return None

  # The old log's volatile lines by masked text, in file order. One that the new log holds as is
  # is not available for another line.
  unchanged = Counter(new_lines)
  candidates = defaultdict(deque)
  for line in old_lines:
    if unchanged[line] > 0:
      unchanged[line] -= 1
      continue
    key = _volatile_key(line)
    if key is not None:
      candidates[key].append(line)
  if not candidates:
    return None

  old_counts = Counter(old_lines)
  changed = False
  result = []
  for line in new_lines:
    if old_counts[line] > 0:
      old_counts[line] -= 1
    else:
      key = _volatile_key(line)
      if (key is not None) and candidates[key]:
        line = candidates[key].popleft()
        changed = True
    result.append(line)
  return '\n'.join(result) if changed else None


def skip_noise(old_text: str, new_text: str) -> str | None:
  """Returns new_text with the noise relative to old_text removed (see the module comment), or
  None if there is none. The returned text uses '\\n' line endings."""
  reordered = reorder_events(old_text, new_text)
  text = reordered if reordered is not None else new_text
  restored = restore_volatile_lines(old_text, text)
  return restored if restored is not None else reordered


def _main(argv: list[str] | None = None) -> int:
  parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
  parser.add_argument('old_log', type=Path)
  parser.add_argument('new_log', type=Path)
  parser.add_argument('-o', '--output', type=Path, help='Write the (possibly reordered) new log here.')
  args = parser.parse_args(argv)

  old_text = args.old_log.read_bytes().decode('utf-8', errors='surrogateescape')
  new_text = args.new_log.read_bytes().decode('utf-8', errors='surrogateescape')

  cleaned = skip_noise(old_text, new_text)
  print('Noise removed to match the old log.' if cleaned is not None else 'No noise to remove.')
  if args.output:
    text = cleaned if cleaned is not None else new_text
    args.output.write_bytes(text.encode('utf-8', errors='surrogateescape'))
  return 0


if __name__ == '__main__':
  sys.exit(_main())
