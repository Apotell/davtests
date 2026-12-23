#!/usr/bin/env python3

"""
Event coverage report for davtests.

Joins three sources:
  1. The event table (share/hldb/events.json in the hlc install): every event hlc and hldb report.
  2. The diagnostics each test reports (golden <name>.log, or a fresh regression output).
  3. The diagnostics each test_*.cpp asserts via Test::findEvent().

and writes report.xlsx (detail), summary.md (CI job summary) and event_coverage.json (the summary's
event-code figures and per-cpp worklist as data, for the dashboards).

Classification of a reported diagnostic (test x code x location):
  Checked        - a non-skipped expect-present assertion matches it
  Satisfied (skipped) - only a skipped expect-present assertion matches it
  Contradiction  - a non-skipped expect-absent assertion matches it
  Known bogus    - only a skipped expect-absent assertion matches it (tracked HLC defect)
  Not checked    - no assertion matches it (incl. tests without a cpp)

Classification of an assertion:
  Checked        - expect-present, matched a report
  Pending        - expect-present, skipped, no report (known missing diagnostic), or
                   expect-absent, skipped, reported (known bogus diagnostic)
  Broken         - expect-present, not skipped, no report (the test should be failing)
  Alternative    - expect-present member of an any-of group that another member satisfied
  Guard          - expect-absent, no report
  Conditional    - inside an if/else and does not hold against this log (not counted as broken/contradiction)
  Contradiction  - expect-absent, not skipped, matched a report
  Satisfied (skipped) - skipped, but already holds: the diagnostic is reported (present) or
                   no longer reported (absent)

A skipped TEST whose findEvent checks all hold is listed as a stale-skip candidate.

Per event code (exactly one bucket, in priority order):
  Checked, Not checked (reported but no test checks it), Pending, Dead
  A code whose only checks assert that it is absent counts as Dead.
"""

import argparse
import fnmatch
import json
import multiprocessing
import os
import re
import shlex
import sys
from collections import Counter as _Counter, defaultdict
from dataclasses import dataclass, field
from pathlib import Path

import log_parser

_this_dirpath = Path(__file__).parent.resolve()
_workspace_dirpath = _this_dirpath.parent

_main_severities = ('FTL', 'SNT', 'ERR', 'WRN')
_note_severities = ('NTE',)
# INF events (progress messages) count for the per-code buckets too, so an INF code a log shows is
# "logged" rather than "not seen". They are left out of the per-event counts (_main_severities).
_info_severities = ('INF',)
_counted_severities = _main_severities + _note_severities + _info_severities

# Event categories left out of the report entirely: their codes are not counted, and their
# events and cpp checks are dropped, the same way as the codes in ignored_events.txt.
_excluded_categories = ('Elab',)

_severity_tags = {
  'Fatal': 'FTL', 'Syntax': 'SNT', 'Error': 'ERR', 'Warning': 'WRN', 'Info': 'INF', 'Note': 'NTE'
}

# Paths (relative to a -wd root, or resolved) that belong to a third-party library
# rather than to the test itself.
_default_external_pattern = (
  r'(^|/)(third_party/|(ovm|uvm|uvmc|vmm)-[0-9][^/]*/|1800\.2-[0-9][^/]*/|svaunit/)'
)

_re_diag = re.compile(r'^\[(?P<sev>[A-Z]{3}):(?P<prefix>[A-Z]{2})(?P<num>\d+)\] (?P<rest>.*)$')
_re_location = re.compile(r'^(?P<path>[$/\\A-Za-z0-9_.][^ ]*?)(?::(?P<line>\d+):(?:(?P<col>\d+):)?)? (?P<msg>.*)$')
_re_continuation = re.compile(r'^\s+(?P<path>\S+?):(?P<line>\d+):(?:(?P<col>\d+):)?\s')
_re_quoted = re.compile(r'"([^"]*)"')
_re_coverage = re.compile(r'^\[COVERAGE\] : (?P<value>\d+(?:\.\d+)?)\s*$')


# --------------------------------------------------------------------------------------------------
# Code table
# --------------------------------------------------------------------------------------------------

@dataclass
class Code:
  name: str
  number: int
  severity: str = ''      # FTL/SNT/ERR/WRN/INF/NTE
  category: str = ''      # EventCategory name: Cmd/Pp/Comp/...
  text: str = ''
  symbol_re: re.Pattern | None = None


_re_placeholder = re.compile(r'\{\{|\}\}|\{(\w+)\}')


def _load_code_table(events_filepath: Path) -> dict[str, Code]:
  """The events hlc and hldb report, from the event table of the hlc install (share/hldb/events.json)."""
  if not events_filepath.is_file():
    raise FileNotFoundError(f'{events_filepath} not found (pass --events-json, or point build/ at an hlc install)')
  codes = {}
  data = json.loads(events_filepath.read_text(encoding='utf-8'))
  for event in data['events']:
    code = Code(event['name'], int(event['code']), category=event['category'])
    code.severity = _severity_tags.get(event['severity'], '')
    code.text = event['message'][0] if event['message'] else ''
    params = event['params']
    # The text parameter stored as argument 0's value (the second parameter, when it is text) is
    # the symbol findEvent() matches.
    symbol = params[1]['name'] if (len(params) > 1) and (params[1]['type'] == 'text') else None
    code.symbol_re = _make_symbol_regex(code.text, symbol)
    codes[code.name] = code
  return codes


def _load_ignore_list(filepath: Path) -> set[str]:
  """EventType names to leave out of the report: one per line, '#' starts a comment."""
  if not filepath.is_file():
    return set()
  names = set()
  for line in filepath.read_text(encoding='utf-8').splitlines():
    name = line.split('#', 1)[0].strip()
    if name:
      names.add(name)
  return names


def _load_blacklist(filepath: Path) -> tuple[list[str], list[str]]:
  """Testcases and source files to leave out of the report: (test id patterns, file patterns).
  One entry per line, '#' starts a comment; 'file:<pattern>' names a source file, anything else
  a test id. See event_blacklist.txt."""
  test_patterns, file_patterns = [], []
  if not filepath.is_file():
    return test_patterns, file_patterns
  for line in filepath.read_text(encoding='utf-8').splitlines():
    entry = line.split('#', 1)[0].strip()
    if not entry:
      continue
    if entry.startswith('file:'):
      pattern = entry[len('file:'):].strip().replace('\\', '/')
      if pattern:
        file_patterns.append(pattern)
    else:
      test_patterns.append(entry.replace('\\', '/').strip('/'))
  return test_patterns, file_patterns


def _file_matches(path: str, pattern: str) -> bool:
  """Whether a log path ($SourceNN/dir/file.sv) matches a blacklist file pattern: a pattern
  without '/' matches the file name, one with '/' matches the end of the path."""
  norm = re.sub(r'^\$\w+/', '', path.replace('\\', '/'))
  if '/' not in pattern:
    return fnmatch.fnmatchcase(norm.rsplit('/', 1)[-1], pattern)
  return fnmatch.fnmatchcase(norm, pattern) or fnmatch.fnmatchcase(norm, '*/' + pattern)


def _drop_blacklisted_files(file_patterns, reports_by_test, assertions_by_test):
  """Drops the log events located in a blacklisted file, and the findEvent() checks whose
  matched events were all dropped (a check names no file, so it is judged by what it matches).
  Returns pattern -> {'tests': set, 'events': n, 'checks': n}."""
  hits = {p: {'tests': set(), 'events': 0, 'checks': 0} for p in file_patterns}
  if not file_patterns:
    return hits

  def pattern_of(report):
    if not report.path:
      return None
    return next((p for p in file_patterns if _file_matches(report.path, p)), None)

  for test_id, reports in list(reports_by_test.items()):
    dropped = {}
    for r in reports:
      p = pattern_of(r)
      if p is not None:
        dropped[id(r)] = p
        hits[p]['tests'].add(test_id)
        hits[p]['events'] += 1
    if not dropped:
      continue
    reports_by_test[test_id] = [r for r in reports if id(r) not in dropped]

    kept = []
    for a in assertions_by_test.get(test_id, []):
      matched = [r for r in reports if _matches(a, r)]
      if matched and all(id(r) in dropped for r in matched):
        hits[dropped[id(matched[0])]]['checks'] += 1
      else:
        kept.append(a)
    if test_id in assertions_by_test:
      assertions_by_test[test_id] = kept
  return hits


def _make_symbol_regex(text: str, symbol: str | None):
  # A message's first line with '{symbol}' captured as 'sym' and every other placeholder matching
  # anything ('{{' and '}}' are literal braces).
  if symbol is None or ('{' + symbol + '}') not in text:
    return None
  pattern = ''
  pos = 0
  captured = False
  for m in _re_placeholder.finditer(text):
    pattern += re.escape(text[pos:m.start()])
    token = m.group(0)
    if token in ('{{', '}}'):
      pattern += re.escape(token[0])
    elif (m.group(1) == symbol) and not captured:
      pattern += '(?P<sym>.*)'
      captured = True
    else:
      pattern += '.*?'
    pos = m.end()
  pattern += re.escape(text[pos:])
  return re.compile('^' + pattern + '$', re.S)


# --------------------------------------------------------------------------------------------------
# Tests (.hlc) and their scope roots
# --------------------------------------------------------------------------------------------------

@dataclass
class TestCase:
  test_id: str            # directory of the .hlc relative to the test dir (as regression.py uses)
  name: str               # .hlc stem
  hlc_filepath: Path
  wd_dirpaths: list = field(default_factory=list)
  cpp_filepaths: list = field(default_factory=list)


def _parse_hlc(filepath: Path) -> list[Path]:
  try:
    tokens = shlex.split(filepath.read_text(encoding='utf-8', errors='replace'), posix=True, comments=True)
  except ValueError:
    tokens = filepath.read_text(encoding='utf-8', errors='replace').split()
  wds = []
  for i, token in enumerate(tokens):
    if token == '-wd' and i + 1 < len(tokens):
      wds.append((filepath.parent / tokens[i + 1]).resolve())
  return wds


def _scan_tests(test_dirpath: Path, filter_re) -> dict[str, TestCase]:
  tests = {}
  for filepath in sorted(test_dirpath.rglob('*.hlc')):
    # Preprocessor cache entries share the extension (e.g. CmdArgs/CacheRejected/stalecache).
    if filepath.name.endswith(('.spp.hlc', '.app.hlc')):
      continue
    test_id = filepath.parent.relative_to(test_dirpath).as_posix()
    if filter_re and not filter_re.search(test_id):
      continue
    tests[test_id] = TestCase(test_id, filepath.stem, filepath, _parse_hlc(filepath))
  return tests


# --------------------------------------------------------------------------------------------------
# Reported diagnostics (log files)
# --------------------------------------------------------------------------------------------------

@dataclass
class Report:
  test_id: str
  severity: str
  prefix: str
  number: int
  code: str               # EventType name, or '?<prefix><number>' when unknown
  path: str
  line: int
  col: int
  message: str
  symbol: str | None
  scope: str              # local / external
  extra_locations: list = field(default_factory=list)   # [(line, col)]
  status: str = ''
  matched_by: list = field(default_factory=list)        # assertion ids


def _find_log(log_dirpath: Path, test: TestCase):
  dirpath = log_dirpath / test.test_id
  for suffix in ('', '.linux', '.osx', '.msys', '.win'):
    filepath = dirpath / f'{test.name}{suffix}.log'
    if filepath.is_file():
      return filepath
  # The regression harness names the log after the test directory, not the .hlc stem.
  for suffix in ('', '.linux', '.osx', '.msys', '.win'):
    filepath = dirpath / f'{dirpath.name}{suffix}.log'
    if filepath.is_file():
      return filepath
  return None


_platform_ids = ('.linux', '.osx', '.msys', '.win', '')


def _extract_test_tarball(data: bytes, test_id: str, out_dirpath, specs=None) -> bool:
  """Copies the diagnostic lines of one test's regression tarball (<test_id>.tar.gz, holding
  <name>/<name>.log, name being the last part of test_id) to <out>/<test_id>/<name>.log.
  Only events (split by log_parser against the event table specs, '[debug]' lines dropped) and
  the coverage line are kept, so the HLDB dumps never hit the disk. Returns False when the
  tarball holds no log."""
  import io
  import tarfile

  name = Path(test_id).name
  with tarfile.open(fileobj=io.BytesIO(data)) as test_strm:
    names = set(test_strm.getnames())
    for platform_id in _platform_ids:
      log_name = f'{name}/{name}{platform_id}.log'
      if log_name in names:
        break
    else:
      return False
    lines = (raw.decode('utf-8', errors='replace') for raw in test_strm.extractfile(log_name))
    kept = []
    for item in log_parser.iter_log(lines, specs):
      if isinstance(item, log_parser.LogEvent):
        if item.m_severity is not None:
          kept.extend(item.m_lines)
      elif _re_coverage.match(item):
        kept.append(item)
  dirpath = Path(out_dirpath) / test_id
  dirpath.mkdir(parents=True, exist_ok=True)
  (dirpath / f'{name}.log').write_text(''.join(f'{line}\n' for line in kept), encoding='utf-8')
  return True


def _extract_regression_archive(args):
  """Copies the diagnostic lines of every test log in one regression shard artifact
  (Regression_*.zip, as uploaded by the regression job) to <out>/<test_id>/<name>.log."""
  import tarfile
  import zipfile

  zip_filepath, out_dirpath, specs = args
  archive_name = Path(zip_filepath).stem
  count = 0
  with zipfile.ZipFile(zip_filepath, 'r') as zip_strm:
    with zip_strm.open(f'{archive_name}.tar.gz') as tar_strm:
      with tarfile.open(fileobj=tar_strm, mode='r|gz') as archive_strm:
        for member in archive_strm:
          if not member.isfile() or not member.name.endswith('.tar.gz'):
            continue
          test_id = Path(member.name[:-len('.tar.gz')]).relative_to(archive_name).as_posix()
          if _extract_test_tarball(archive_strm.extractfile(member).read(), test_id, out_dirpath, specs):
            count += 1
  return zip_filepath, count


class _ScopeResolver:
  def __init__(self, wd_dirpaths, external_re, workspace_dirpath: Path):
    self.m_wds = wd_dirpaths
    self.m_external_re = external_re
    self.m_workspace = workspace_dirpath
    self.m_cache = {}

  def scope(self, path: str) -> str:
    cached = self.m_cache.get(path)
    if cached is not None:
      return cached

    result = 'local'
    norm = path.replace('\\', '/')
    m = re.match(r'^\$Source\d+/(.*)$', norm)
    if m:
      rel = m.group(1)
      resolved = None
      for wd in self.m_wds:
        candidate = wd / rel
        if candidate.exists():
          resolved = candidate
          break
      probe = rel
      if resolved is not None:
        try:
          probe = resolved.relative_to(self.m_workspace).as_posix()
        except ValueError:
          probe = resolved.as_posix()
      if self.m_external_re.search(probe) or self.m_external_re.search(rel):
        result = 'external'

    self.m_cache[path] = result
    return result


def _parse_log(args):
  test, log_filepath, code_by_number, specs, external_pattern, workspace_dirpath = args
  resolver = _ScopeResolver(test.wd_dirpaths, re.compile(external_pattern, re.I), workspace_dirpath)
  reports = []
  coverage = None
  with open(log_filepath, encoding='utf-8', errors='replace') as strm:
    for item in log_parser.iter_log(strm, specs):
      if not isinstance(item, log_parser.LogEvent):
        cov = _re_coverage.match(item)
        if cov:
          coverage = float(cov.group('value'))
        continue
      if item.m_severity not in _counted_severities:
        continue
      m = _re_diag.match(item.header)
      if not m:
        continue

      number = int(m.group('num'))
      code = code_by_number.get(number)
      rest = m.group('rest')
      path, line, col, message = '', 0, 0, rest
      lm = _re_location.match(rest)
      if lm and (lm.group('path').startswith(('$', '/', '\\')) or '/' in lm.group('path')):
        path = lm.group('path')
        line = int(lm.group('line') or 0)
        col = int(lm.group('col') or 0)
        message = lm.group('msg')

      stripped = message[:-1] if message.endswith(('.', ',')) else message
      symbol = None
      if code is not None and code.symbol_re is not None:
        sm = code.symbol_re.match(stripped)
        if sm:
          symbol = sm.group('sym')
      if symbol is None:
        qm = _re_quoted.search(message)
        if qm:
          symbol = qm.group(1)

      report = Report(
        test_id=test.test_id,
        severity=m.group('sev'),
        prefix=m.group('prefix'),
        number=number,
        code=code.name if code else f'?{m.group("prefix")}{m.group("num")}',
        path=path, line=line, col=col,
        message=message,
        symbol=symbol,
        scope=resolver.scope(path) if path else 'local',
      )
      # Secondary locations ("<file>:<line>: previous definition"); context notes and the lines
      # of a multi-line value do not match.
      for continuation in item.continuations:
        cm = _re_continuation.match(continuation)
        if cm:
          report.extra_locations.append((int(cm.group('line')), int(cm.group('col') or 0)))
      reports.append(report)
  return test.test_id, reports, coverage


# --------------------------------------------------------------------------------------------------
# Asserted diagnostics (test_*.cpp static scan)
# --------------------------------------------------------------------------------------------------

@dataclass
class Assertion:
  aid: int
  test_id: str
  cpp_filepath: str
  cpp_line: int
  test_name: str          # Fixture.Name, or helper name for unresolved helpers
  code: str
  symbol: str | None      # None = not narrowed by symbol
  line: int
  col: int
  polarity: str           # present / absent
  skipped: bool
  source: str             # direct / variable / helper
  group: int              # any-of group id (0 = none)
  conditional: bool = False   # inside an if/else, so it may not run in every configuration
  status: str = ''
  matched: list = field(default_factory=list)


@dataclass
class Unparsed:
  test_id: str
  cpp_filepath: str
  cpp_line: int
  context: str
  reason: str


def _mask_cpp(text: str):
  """Returns (code, masked): comments blanked in both; string/char contents also blanked in masked."""
  code = list(text)
  masked = list(text)
  i, n = 0, len(text)
  while i < n:
    c = text[i]
    if c == '/' and i + 1 < n and text[i + 1] == '/':
      j = text.find('\n', i)
      j = n if j < 0 else j
      for k in range(i, j):
        code[k] = masked[k] = ' '
      i = j
    elif c == '/' and i + 1 < n and text[i + 1] == '*':
      j = text.find('*/', i + 2)
      j = n if j < 0 else j + 2
      for k in range(i, j):
        if text[k] != '\n':
          code[k] = masked[k] = ' '
      i = j
    elif c == 'R' and text.startswith('R"', i):
      m = re.match(r'R"([^(\s]*)\(', text[i:])
      if m:
        end = text.find(')' + m.group(1) + '"', i)
        end = n if end < 0 else end + len(m.group(1)) + 2
        for k in range(i + 2, end - 1):
          if text[k] != '\n':
            masked[k] = ' '
        i = end
      else:
        i += 1
    elif c in '"\'':
      j = i + 1
      while j < n and text[j] != c and text[j] != '\n':
        j += 2 if text[j] == '\\' else 1
      for k in range(i + 1, min(j, n)):
        masked[k] = ' '
      i = j + 1
    else:
      i += 1
  return ''.join(code), ''.join(masked)


def _match_close(masked: str, start: int, open_ch: str, close_ch: str) -> int:
  depth = 0
  for i in range(start, len(masked)):
    if masked[i] == open_ch:
      depth += 1
    elif masked[i] == close_ch:
      depth -= 1
      if depth == 0:
        return i
  return len(masked) - 1


def _split_args(code: str, masked: str, start: int, end: int):
  args, depth, last = [], 0, start
  for i in range(start, end):
    ch = masked[i]
    if ch in '([{':
      depth += 1
    elif ch in ')]}':
      depth -= 1
    elif ch == ',' and depth == 0:
      args.append(code[last:i].strip())
      last = i + 1
  tail = code[last:end].strip()
  if tail or args:
    args.append(tail)
  return args


_control_keywords = {'if', 'for', 'while', 'switch', 'catch', 'do', 'else', 'return', 'sizeof'}


@dataclass
class _Region:
  kind: str               # test / function / class / block
  name: str
  start: int              # offset of '{'
  end: int                # offset of matching '}'
  fixture: str = ''


def _find_regions(masked: str) -> list[_Region]:
  regions = []
  stack = []
  header_start = 0
  for i, ch in enumerate(masked):
    if ch == '{':
      header = masked[header_start:i].strip()
      region = _Region('block', '', i, -1)
      m = re.search(r'\bTEST(?:_F|_P)?\s*\(\s*(\w+)\s*,\s*(\w+)\s*\)\s*$', header)
      if m:
        region.kind, region.name, region.fixture = 'test', f'{m.group(1)}.{m.group(2)}', m.group(1)
      else:
        mc = re.search(r'\b(?:class|struct)\s+(\w+)[^;()]*$', header)
        if mc:
          region.kind, region.name = 'class', mc.group(1)
        else:
          mf = re.search(r'(?:^|[\s*&:~])(\w+)\s*\((?:[^()]|\([^()]*\))*\)\s*(?:const|override|noexcept|final|\s)*(?::[^{}]*)?$', header)
          if mf and mf.group(1) not in _control_keywords and not re.search(r'[=\]]\s*\(', header[-200:]):
            region.kind, region.name = 'function', mf.group(1)
          elif re.search(r'(^|[\s;}])(if\s*\(.*\)|else)\s*$', header, re.S):
            region.kind = 'cond'
      stack.append(region)
      regions.append(region)
      header_start = i + 1
    elif ch == '}':
      if stack:
        stack.pop().end = i
      header_start = i + 1
    elif ch == ';':
      header_start = i + 1
  for region in regions:
    if region.end < 0:
      region.end = len(masked) - 1
  return regions


def _innermost(regions, offset, kinds):
  best = None
  for region in regions:
    if region.kind in kinds and region.start < offset < region.end:
      if best is None or region.start > best.start:
        best = region
  return best


def _statement_bounds(masked: str, offset: int):
  depth, i = 0, offset
  while i > 0:
    ch = masked[i - 1]
    if ch in ')]':
      depth += 1
    elif ch in '([':
      if depth == 0:
        pass
      else:
        depth -= 1
    elif ch in ';{}' and depth == 0:
      break
    i -= 1
  start = i
  depth, j = 0, offset
  while j < len(masked):
    ch = masked[j]
    if ch in '([{':
      depth += 1
    elif ch in ')]}':
      if depth == 0:
        break
      depth -= 1
    elif ch == ';' and depth == 0:
      break
    j += 1
  return start, j


def _first_statement_is_skip(code: str, region: _Region) -> bool:
  body = code[region.start + 1:region.end].lstrip()
  return body.startswith('GTEST_SKIP')


_re_code_literal = re.compile(r'^(?:::)?(?:hlc::|hldb::)?EventType::(\w+)$')
_re_string_literal = re.compile(r'^(?:std::string(?:_view)?\s*[({]\s*)?"((?:[^"\\]|\\.)*)"\s*[)}]?$')
_re_int_literal = re.compile(r'^(\d+)[uU]?$')


_c_escapes = {'n': '\n', 't': '\t', 'r': '\r', '0': '\0'}


def _unescape_c_string(text: str) -> str:
  """The value of a C++ string literal's body: "\\\\p" is the two characters \\p, "\\"" is a quote."""
  return re.sub(r'\\(.)', lambda m: _c_escapes.get(m.group(1), m.group(1)), text, flags=re.S)


def _parse_call_args(args, codes):
  """findEvent(type[, symbol][, line[, col]]) -> (code or None, code_arg, symbol, line, col)"""
  if not args:
    return None, '', None, 0, 0
  m = _re_code_literal.match(args[0].replace(' ', ''))
  code = m.group(1) if m and m.group(1) in codes else None
  symbol, line, col = None, 0, 0
  rest = args[1:]
  if rest:
    sm = _re_string_literal.match(rest[0])
    im = _re_int_literal.match(rest[0])
    if sm:
      symbol = _unescape_c_string(sm.group(1))
      rest = rest[1:]
    elif im:
      pass
    else:
      vm = re.match(r'^(\w+)$', rest[0])
      symbol = ('var', vm.group(1)) if vm else ('expr', rest[0])
      rest = rest[1:]
  if rest:
    im = _re_int_literal.match(rest[0])
    line = int(im.group(1)) if im else -1
  if len(rest) > 1:
    im = _re_int_literal.match(rest[1])
    col = int(im.group(1)) if im else -1
  return code, args[0], symbol, line, col


def _truth_of_expr(expr: str, call_span):
  """Given an expression text containing a findEvent call, returns True if the expression
  is truthy when the event is found, False if truthy when not found, None if unknown."""
  s, e = call_span
  after = expr[e:].lstrip()
  before = expr[:s].rstrip()
  negated = before.endswith('!') and not before.endswith('!=')
  if after.startswith('!= nullptr') or after.startswith('!=nullptr'):
    return not negated
  if after.startswith('== nullptr') or after.startswith('==nullptr'):
    return negated
  if before.endswith('nullptr !=') or before.endswith('nullptr!='):
    return True
  if before.endswith('nullptr ==') or before.endswith('nullptr=='):
    return False
  return not negated


def _polarity_from_assert(stmt: str, needle_span):
  """stmt contains the needle (a findEvent call or a variable) inside an assertion macro.
  Returns 'present'/'absent'/None."""
  m = re.match(r'\s*(ASSERT|EXPECT)_(NE|EQ|TRUE|FALSE)\s*\(', stmt)
  if not m:
    return None
  kind = m.group(2)
  if kind in ('NE', 'EQ'):
    inner = stmt[m.end():]
    if 'nullptr' not in inner and 'NULL' not in inner:
      return None
    return 'present' if kind == 'NE' else 'absent'
  truth = _truth_of_expr(stmt, needle_span)
  if truth is None:
    return None
  found_when_true = truth
  if kind == 'TRUE':
    return 'present' if found_when_true else 'absent'
  return 'absent' if found_when_true else 'present'


def _loop_values(code: str, region: _Region, offset: int, var: str):
  """If 'var' is the variable of an enclosing range-for over a braced list of string literals,
  returns those literals; otherwise None."""
  found = None
  pattern = r'for\s*\(\s*(?:const\s+)?[\w:<>]+\s*[&*]?\s*(?:const\s+)?(\w+)\s*:\s*\{([^{}]*)\}\s*\)'
  for m in re.finditer(pattern, code[region.start:offset]):
    if m.group(1) == var:
      found = m
  if found is None:
    return None
  values = []
  for item in found.group(2).split(','):
    item = item.strip()
    if not item:
      continue
    sm = _re_string_literal.match(item)
    if not sm:
      return None
    values.append(sm.group(1))
  return values or None


def _var_polarity(code: str, masked: str, region: _Region, var: str, after: int, var_truth: bool):
  """Finds an assertion on 'var' after offset 'after' within region. var_truth: var is truthy
  when the event is found. Returns (polarity or None, conditional_skip, group_key)."""
  meaning, cond_skip, group_key = _var_polarity_impl(code, region, var, after)
  if meaning is None:
    return None, False, None
  if meaning in ('nonnull', 'truthy'):
    return ('present' if var_truth else 'absent'), cond_skip, group_key
  return ('absent' if var_truth else 'present'), cond_skip, group_key


def _var_polarity_impl(code: str, region: _Region, var: str, after: int):
  body = code[after:region.end]
  vre = re.escape(var)
  skip_pats = [
    (rf'if\s*\(\s*{vre}\s*==\s*nullptr\s*\)\s*\{{?\s*GTEST_SKIP', 'nonnull'),
    (rf'if\s*\(\s*!\s*{vre}\s*\)\s*\{{?\s*GTEST_SKIP', 'truthy'),
    (rf'if\s*\(\s*{vre}\s*!=\s*nullptr\s*\)\s*\{{?\s*GTEST_SKIP', 'null'),
    (rf'if\s*\(\s*{vre}\s*\)\s*\{{?\s*GTEST_SKIP', 'falsy'),
  ]
  pats = [(p, m, True) for p, m in skip_pats] + [(p, m, False) for p, m in [
    (rf'(ASSERT|EXPECT)_NE\s*\(\s*{vre}\s*,\s*(nullptr|NULL)\s*\)|(ASSERT|EXPECT)_NE\s*\(\s*(nullptr|NULL)\s*,\s*{vre}\s*\)', 'nonnull'),
    (rf'(ASSERT|EXPECT)_EQ\s*\(\s*{vre}\s*,\s*(nullptr|NULL)\s*\)|(ASSERT|EXPECT)_EQ\s*\(\s*(nullptr|NULL)\s*,\s*{vre}\s*\)', 'null'),
    (rf'(ASSERT|EXPECT)_TRUE\s*\(\s*{vre}\s*(!=\s*nullptr\s*)?\)', 'truthy'),
    (rf'(ASSERT|EXPECT)_FALSE\s*\(\s*{vre}\s*(!=\s*nullptr\s*)?\)', 'falsy'),
    (rf'(ASSERT|EXPECT)_TRUE\s*\(\s*{vre}\s*==\s*nullptr\s*\)', 'falsy'),
    (rf'(ASSERT|EXPECT)_FALSE\s*\(\s*{vre}\s*==\s*nullptr\s*\)', 'truthy'),
    (rf'(ASSERT|EXPECT)_TRUE\s*\(\s*!\s*{vre}\s*\)', 'falsy'),
    (rf'(ASSERT|EXPECT)_FALSE\s*\(\s*!\s*{vre}\s*\)', 'truthy'),
    (rf'if\s*\(\s*{vre}\s*==\s*nullptr\s*\)\s*\{{?\s*(return|FAIL|ADD_FAILURE)', 'nonnull'),
    (rf'if\s*\(\s*!\s*{vre}\s*\)\s*\{{?\s*(return|FAIL|ADD_FAILURE)', 'truthy'),
  ]]
  best = None
  for pat, meaning, skip in pats:
    m = re.search(pat, body)
    if m and (best is None or m.start() < best[0]):
      best = (m.start(), meaning, skip, None)

  # EXPECT_TRUE(a || b) / EXPECT_FALSE(a || b): a boolean combination of variables.
  for m in re.finditer(r'(ASSERT|EXPECT)_(TRUE|FALSE)\s*\(', body):
    if best is not None and m.start() > best[0]:
      break
    close = _match_close(body, m.end() - 1, '(', ')')
    inner = body[m.end():close]
    if not re.search(rf'(?<![\w.>]){vre}\b', inner):
      continue
    if not re.fullmatch(r'[\s\w!|&()]*', inner):
      continue
    negated = re.search(rf'!\s*{vre}\b', inner) is not None
    truthy = (m.group(2) == 'TRUE') != negated
    group_key = after + m.start() if ('||' in inner and truthy) else None
    best = (m.start(), 'truthy' if truthy else 'falsy', False, group_key)
    break

  if best is None:
    # A dereference (err->getLocations()) without a guard implies the test expects it present.
    if re.search(rf'\b{vre}\s*->', body):
      return 'nonnull', False, None
    return None, False, None
  return best[1], best[2], best[3]


def _scan_cpp(args):
  test_ids, cpp_filepath, codes = args
  text = Path(cpp_filepath).read_text(encoding='utf-8', errors='replace')
  code, masked = _mask_cpp(text)
  regions = _find_regions(masked)
  line_starts = [0] + [i + 1 for i, ch in enumerate(text) if ch == '\n']

  def lineno(offset):
    lo, hi = 0, len(line_starts)
    while lo + 1 < hi:
      mid = (lo + hi) // 2
      if line_starts[mid] <= offset:
        lo = mid
      else:
        hi = mid
    return lo + 1

  fixture_skipped = set()
  for region in regions:
    if region.kind == 'function' and region.name in ('SetUpTestSuite', 'SetUp', 'SetUpTestCase'):
      if _first_statement_is_skip(code, region):
        cls = _innermost(regions, region.start, ('class',))
        if cls:
          fixture_skipped.add(cls.name)

  skip_points = defaultdict(list)    # test region start -> offsets of unconditional GTEST_SKIP
  for m in re.finditer(r'\bGTEST_SKIP\s*\(', masked):
    inner = _innermost(regions, m.start(), ('test', 'function', 'class', 'block'))
    if inner is not None and inner.kind == 'test':
      s0, _ = _statement_bounds(masked, m.start())
      if masked[s0:m.start()].strip() == '':
        skip_points[inner.start].append(m.start())

  def is_skipped(test_region, offset=None):
    if test_region is None:
      return False
    if offset is not None and any(p < offset for p in skip_points.get(test_region.start, [])):
      return True
    if test_region.fixture in fixture_skipped:
      return True
    if '.DISABLED_' in '.' + test_region.name.split('.', 1)[-1] or test_region.name.split('.', 1)[-1].startswith('DISABLED_'):
      return True
    return _first_statement_is_skip(code, test_region)

  # (helper name) -> (polarity, symbol param index, code is list) for helpers that call
  # findEvent with a non-literal code.
  helpers = {}
  calls = []     # (offset, end, args)
  for m in re.finditer(r'\bfindEvent\s*\(', masked):
    open_paren = m.end() - 1
    close = _match_close(masked, open_paren, '(', ')')
    calls.append((m.start(), close + 1, _split_args(code, masked, open_paren + 1, close)))

  raw = []       # dicts before group/aid assignment
  unparsed = []
  group_counter = [0]

  def new_group():
    group_counter[0] += 1
    return group_counter[0]

  var_groups = {}   # (region start, var) -> group id

  for start, end, cargs in calls:
    test_region = _innermost(regions, start, ('test',))
    func_region = _innermost(regions, start, ('test', 'function'))
    if func_region is None:
      continue
    code_name, code_arg, symbol, line, col = _parse_call_args(cargs, codes)
    s0, s1 = _statement_bounds(masked, start)
    stmt = code[s0:s1]
    span = (start - s0, end - s0)
    cond_region = _innermost(regions, start, ('cond',))
    conditional = (cond_region is not None and cond_region.start > func_region.start) or \
      re.match(r'\s*(if|else)\b', stmt) is not None
    polarity = None
    source = 'direct'
    group = 0

    if code_name is None:
      # Non-literal code: a helper taking the code as a parameter.
      if func_region.kind == 'function':
        pol = _polarity_from_assert(stmt, span)
        if pol is None:
          vm = re.match(r'\s*(?:[\w:<>,\s*&]+?\s+)?(\w+)\s*=\s*', stmt)
          if vm and stmt.find('findEvent') > vm.end() - 1:
            pol = _var_polarity(code, masked, func_region, vm.group(1), s1, _truth_of_expr(stmt, span))[0]
        helpers[func_region.name] = pol
        continue
      unparsed.append(Unparsed('', cpp_filepath, lineno(start), stmt.strip()[:200], f'non-literal code "{code_arg}"'))
      continue

    polarity = _polarity_from_assert(stmt, span)
    cond_skip = False
    if polarity is None:
      vm = re.match(r'\s*(?:(?:const|static|auto|bool|[\w:<>]+)\s*[*&]?\s*(?:const\s+)?)*?(\w+)\s*=\s*(?!=)', stmt)
      if vm and stmt.find('findEvent') >= vm.end():
        var = vm.group(1)
        truth = _truth_of_expr(stmt, span)
        polarity, cond_skip, group_key = _var_polarity(code, masked, func_region, var, s1, truth)
        source = 'variable'
        key = (func_region.start, 'assert', group_key) if group_key is not None else (func_region.start, var)
        if key in var_groups:
          group = var_groups[key]
        else:
          var_groups[key] = group = new_group()
      else:
        # An 'if (err == nullptr) err = findEvent(...)' reassignment chain.
        vm2 = re.search(r'(\w+)\s*=\s*$', code[s0:start])
        if vm2:
          key = (func_region.start, vm2.group(1))
          group = var_groups.get(key, 0) or new_group()
          var_groups[key] = group
          polarity, cond_skip, _ = _var_polarity(code, masked, func_region, vm2.group(1), s1, True)
          source = 'variable'

    if polarity is None:
      unparsed.append(Unparsed('', cpp_filepath, lineno(start), stmt.strip()[:200], 'polarity not determined'))
      continue

    # Several findEvent calls joined by || in one expression form an any-of group when present.
    if group == 0 and stmt.count('findEvent') > 1 and '||' in stmt and polarity == 'present':
      key = (func_region.start, s0)
      group = var_groups.get(key) or new_group()
      var_groups[key] = group

    # A non-literal symbol: expand a range-for over string literals, otherwise give up.
    symbols = [symbol]
    if isinstance(symbol, tuple):
      values = _loop_values(code, func_region, start, symbol[1]) if symbol[0] == 'var' else None
      if values is None:
        reason = ('symbol is a helper parameter' if func_region.kind == 'function'
                  else f'non-literal symbol "{symbol[1]}"')
        unparsed.append(Unparsed('', cpp_filepath, lineno(start), stmt.strip()[:200], reason))
        continue
      symbols = values

    for sym in symbols:
      if func_region.kind == 'function':
        # A literal findEvent inside a fixture helper: credit it to every caller, polarity as found.
        raw.append(dict(cpp_line=lineno(start), test_name=f'{func_region.name}()', code=code_name, symbol=sym,
                        line=max(line, 0), col=max(col, 0), polarity=polarity, skipped=cond_skip, source='helper',
                        group=group, helper=func_region.name, conditional=conditional))
      else:
        raw.append(dict(cpp_line=lineno(start), test_name=test_region.name if test_region else func_region.name,
                        code=code_name, symbol=sym, line=max(line, 0), col=max(col, 0), polarity=polarity,
                        skipped=is_skipped(test_region, start) or cond_skip, source=source, group=group, helper=None,
                        conditional=conditional))

  # Resolve helpers: a literal-code helper's assertion is attributed to each TEST that calls it.
  literal_helpers = defaultdict(list)
  for item in raw:
    if item['helper']:
      literal_helpers[item['helper']].append(item)
  final = [item for item in raw if not item['helper']]

  for region in regions:
    if region.kind != 'test':
      continue
    body_code = code[region.start:region.end]
    body_mask = masked[region.start:region.end]
    for name, items in literal_helpers.items():
      hm = re.search(rf'\b{re.escape(name)}\s*\(', body_mask)
      if hm:
        for item in items:
          clone = dict(item)
          clone['test_name'] = region.name
          clone['skipped'] = clone['skipped'] or is_skipped(region, region.start + hm.start())
          clone['helper'] = None
          final.append(clone)
    for name, pol in helpers.items():
      for m in re.finditer(rf'\b{re.escape(name)}\s*\(', body_mask):
        open_paren = m.end() - 1
        close = _match_close(body_mask, open_paren, '(', ')')
        call_text = body_code[open_paren + 1:close]
        call_codes = [c for c in re.findall(r'\bEventType::(\w+)\b', call_text) if c in codes]
        if not call_codes:
          continue
        if pol is None:
          unparsed.append(Unparsed('', cpp_filepath, lineno(region.start + m.start()), body_code[m.start():close + 1].strip()[:200],
                                   f'helper {name}() polarity not determined'))
          continue
        call_args = _split_args(body_code, body_mask, open_paren + 1, close)
        is_name = lambda a: re.fullmatch(r'\w+', a) and not re.fullmatch(r'[A-Z][A-Z0-9_]*|\d+|true|false|nullptr', a)
        symbols = None
        for arg in call_args:
          sm = _re_string_literal.match(arg)
          if sm:
            symbols = [sm.group(1)]
            break
        if symbols is None:
          names = [a for a in call_args if is_name(a)]
          if names:
            symbols = _loop_values(code, region, region.start + m.start(), names[0])
            if symbols is None:
              unparsed.append(Unparsed('', cpp_filepath, lineno(region.start + m.start()),
                                       body_code[m.start():close + 1].strip()[:200], f'helper {name}() symbol not resolved'))
              continue
        for sym in symbols or [None]:
          group = new_group() if len(call_codes) > 1 and pol == 'present' else 0
          for c in call_codes:
            final.append(dict(cpp_line=lineno(region.start + m.start()), test_name=region.name, code=c,
                              symbol=sym, line=0, col=0, polarity=pol,
                              skipped=is_skipped(region, region.start + m.start()), source='helper', group=group,
                              helper=None, conditional=False))

  for item in unparsed:
    item.test_id = ','.join(test_ids)
  return test_ids, cpp_filepath, final, unparsed


def _link_cpp(test_dirpath: Path, tests: dict[str, TestCase]):
  by_hlc = {t.hlc_filepath.resolve(): t for t in tests.values()}
  links = []
  for cpp in sorted(test_dirpath.rglob('test_*.cpp')):
    text = cpp.read_text(encoding='utf-8', errors='replace')
    targets = []
    for name in re.findall(r'"([^"]+\.hlc)"', text):
      test = by_hlc.get((cpp.parent / name).resolve())
      if test:
        targets.append(test.test_id)
    if not targets:
      for hlc in cpp.parent.glob('*.hlc'):
        test = by_hlc.get(hlc.resolve())
        if test:
          targets.append(test.test_id)
    if targets:
      for test_id in targets:
        tests[test_id].cpp_filepaths.append(cpp)
      links.append((targets, cpp))
  return links


def _fixture_targets(cpp: Path, tests: dict[str, TestCase]) -> dict[str, str]:
  """Fixture name -> test id, for a cpp that compiles several .hlc files from separate fixtures (one
  fixture per test, as in CmdArgs/test_CmdArgs.cpp). Each .hlc literal belongs to the class declared
  last before it. A fixture naming more than one .hlc is left out, so its assertions keep every target."""
  by_hlc = {t.hlc_filepath.resolve(): t for t in tests.values()}
  text = cpp.read_text(encoding='utf-8', errors='replace')
  owners = defaultdict(set)
  fixture = None
  for m in re.finditer(r'\bclass\s+(\w+)\b|"([^"]+\.hlc)"', text):
    if m.group(1):
      fixture = m.group(1)
    elif fixture:
      test = by_hlc.get((cpp.parent / m.group(2)).resolve())
      if test:
        owners[fixture].add(test.test_id)
  return {f: next(iter(ids)) for f, ids in owners.items() if len(ids) == 1}


# --------------------------------------------------------------------------------------------------
# Join
# --------------------------------------------------------------------------------------------------

def _matches(assertion: Assertion, report: Report) -> bool:
  if assertion.code != report.code:
    return False
  if assertion.symbol is not None and assertion.symbol != report.symbol:
    return False
  if assertion.line > 0:
    locations = [(report.line, report.col)] + report.extra_locations
    if not any(l == assertion.line and (assertion.col <= 0 or c == assertion.col) for l, c in locations):
      return False
  return True


def _join(tests, reports_by_test, assertions_by_test):
  for test_id in tests:
    reports = reports_by_test.get(test_id, [])
    assertions = assertions_by_test.get(test_id, [])

    for a in assertions:
      for r in reports:
        if _matches(a, r):
          a.matched.append(r)
          r.matched_by.append(a)

    satisfied_groups = {a.group for a in assertions if a.group and a.polarity == 'present' and a.matched}

    for a in assertions:
      if a.polarity == 'present':
        if a.matched:
          a.status = 'Satisfied (skipped)' if a.skipped else 'Checked'
        elif a.group and a.group in satisfied_groups:
          a.status = 'Alternative'
        elif a.skipped:
          a.status = 'Pending'
        else:
          a.status = 'Conditional' if a.conditional else 'Broken'
      elif a.skipped:
        # A skipped expect-absent tracks a known bogus diagnostic: still reported -> pending,
        # gone -> the skip can be removed.
        a.status = 'Pending' if a.matched else 'Satisfied (skipped)'
      elif a.matched:
        a.status = 'Conditional' if a.conditional else 'Contradiction'
      else:
        a.status = 'Guard'

    for r in reports:
      live = [a for a in r.matched_by if not a.skipped]
      if any(a.polarity == 'absent' and not a.conditional for a in live):
        r.status = 'Contradiction'
      elif any(a.polarity == 'present' for a in live):
        r.status = 'Checked'
      elif any(a.polarity == 'present' for a in r.matched_by):
        r.status = 'Satisfied (skipped)'
      elif any(a.polarity == 'absent' for a in live):
        r.status = 'Conditional'
      elif r.matched_by:
        r.status = 'Known bogus'
      else:
        r.status = 'Not checked'


def _code_buckets(codes, all_reports, all_assertions):
  stats = {}
  for name, code in codes.items():
    stats[name] = dict(code=code, local=0, local_tests=set(), external=0, external_tests=set(),
                       present=0, present_matched=0, present_skipped=0, absent=0, tests_example=[])

  def get(name):
    if name not in stats:
      stats[name] = dict(code=None, local=0, local_tests=set(), external=0, external_tests=set(),
                         present=0, present_matched=0, present_skipped=0, absent=0, tests_example=[])
    return stats[name]

  for r in all_reports:
    s = get(r.code)
    if r.scope == 'local':
      s['local'] += 1
      s['local_tests'].add(r.test_id)
    else:
      s['external'] += 1
      s['external_tests'].add(r.test_id)

  for a in all_assertions:
    s = get(a.code)
    if a.polarity == 'present':
      if a.skipped:
        s['present_skipped'] += 1
      else:
        s['present'] += 1
        if a.matched:
          s['present_matched'] += 1
    else:
      s['absent'] += 1

  for s in stats.values():
    if s['present_matched']:
      bucket = 'Checked'
    elif s['local'] or s['external']:
      bucket = 'Not checked'
    elif s['present'] or s['present_skipped']:
      bucket = 'Pending'
    else:
      # Never reported and no test expects it; checks that it is absent do not count.
      bucket = 'Dead'
    s['bucket'] = bucket
    s['tests_example'] = sorted(s['local_tests'] or s['external_tests'])[:5]
  return stats


# --------------------------------------------------------------------------------------------------
# Output
# --------------------------------------------------------------------------------------------------

def _code_label(stats_entry, name):
  code = stats_entry['code']
  if code is None:
    return name.lstrip('?'), ''
  return f'{code.number:04d}', code.category


def _write_xlsx(filepath, codes, tests, stats, reports_by_test, assertions_by_test, unparsed, missing_logs, summary_rows,
                blacklist_rows=()):
  from openpyxl import Workbook
  from openpyxl.styles import Font, PatternFill
  from openpyxl.utils import get_column_letter

  wb = Workbook(write_only=True)
  bold = Font(bold=True)
  fills = {
    'Checked': PatternFill('solid', fgColor='C6EFCE'),
    'All checked': PatternFill('solid', fgColor='C6EFCE'),
    'Partly checked': PatternFill('solid', fgColor='FFEB9C'),
    'No cpp': PatternFill('solid', fgColor='FFEB9C'),
    'Problem': PatternFill('solid', fgColor='FFC7CE'),
    'Not checked': PatternFill('solid', fgColor='FFEB9C'),
    'Contradiction': PatternFill('solid', fgColor='FFC7CE'),
    'Broken': PatternFill('solid', fgColor='FFC7CE'),
    'Pending': PatternFill('solid', fgColor='DDEBF7'),
    'Conditional': PatternFill('solid', fgColor='FCE4D6'),
    'Satisfied (skipped)': PatternFill('solid', fgColor='E4DFEC'),
    'Dead': PatternFill('solid', fgColor='D9D9D9'),
  }

  from openpyxl.cell.cell import ILLEGAL_CHARACTERS_RE

  def clean(value):
    if isinstance(value, str):
      value = ILLEGAL_CHARACTERS_RE.sub('?', value)
      return value[:32000]
    return value

  def sheet(title, headers, rows, widths=None, status_col=None):
    rows = [[clean(v) for v in row] for row in rows]
    ws = wb.create_sheet(title)
    ws.freeze_panes = 'A2'
    for i, w in enumerate(widths or []):
      ws.column_dimensions[get_column_letter(i + 1)].width = w
    from openpyxl.cell import WriteOnlyCell
    header_cells = []
    for h in headers:
      c = WriteOnlyCell(ws, value=h)
      c.font = bold
      header_cells.append(c)
    ws.append(header_cells)
    for row in rows:
      if status_col is not None and row[status_col] in fills:
        cells = []
        for i, v in enumerate(row):
          c = WriteOnlyCell(ws, value=v)
          if i == status_col:
            c.fill = fills[row[status_col]]
          cells.append(c)
        ws.append(cells)
      else:
        ws.append(list(row))
    if rows:
      ws.auto_filter.ref = f'A1:{get_column_letter(len(headers))}{len(rows) + 1}'

  # Summary
  sheet('Summary', ['Metric', 'Value'], summary_rows, [48, 90])

  # By code
  rows = []
  for name, s in sorted(stats.items(), key=lambda kv: (['Checked', 'Not checked', 'Pending', 'Dead'].index(kv[1]['bucket']), kv[0])):
    code = s['code']
    if code is None:
      # An id that is not in events.json comes from a stale log; it is listed under Problems.
      continue
    rows.append([
      name,
      code.number if code else name.lstrip('?'),
      code.category if code else '(unknown)',
      code.severity if code else '',
      code.text if code else '',
      s['bucket'],
      s['local'], len(s['local_tests']),
      s['external'], len(s['external_tests']),
      s['present'], s['present_matched'], s['present_skipped'], s['absent'],
      ', '.join(s['tests_example']),
    ])
  sheet('By code', ['Code', 'Number', 'Category', 'Severity', 'Message', 'Bucket',
                    'Local reports', 'Local tests', 'External reports', 'External tests',
                    'Expect-present asserts', 'Expect-present matched', 'Expect-present skipped', 'Expect-absent asserts',
                    'Example tests'],
        rows, [44, 9, 9, 9, 60, 14, 12, 11, 14, 13, 14, 14, 14, 14, 80], status_col=5)

  # By test: one row per test with its coverage and the codes in each state.
  def code_list(items):
    counts = defaultdict(int)
    for item in items:
      counts[item.code] += 1
    return ', '.join(f'{c} ({n})' if n > 1 else c for c, n in sorted(counts.items()))

  rows = []
  for test_id, test in tests.items():
    status, main, checked, not_checked, missing = _test_status(test, reports_by_test, assertions_by_test, missing_logs)
    rows.append([
      test_id, 'yes' if test.cpp_filepaths else 'no', status,
      round(100.0 * len(checked) / len(main), 1) if main else None,
      len(main), len(checked), len(not_checked),
      code_list(not_checked), code_list(missing),
    ])
  sheet('By test', ['Test', 'Has cpp', 'Status', 'Coverage %', 'Reported', 'Checked', 'Not checked',
                    'Reported codes not checked', 'Expected but missing'],
        rows, [60, 8, 18, 11, 10, 9, 11, 70, 50], status_col=2)

  # Problems
  rows = []
  for test_id in tests:
    for r in reports_by_test.get(test_id, []):
      if r.status == 'Contradiction':
        a = next(a for a in r.matched_by if a.polarity == 'absent' and not a.skipped)
        rows.append(['Contradiction', test_id, r.code, f'{r.path}:{r.line}:{r.col}',
                     f'{Path(a.cpp_filepath).name}:{a.cpp_line} {a.test_name}', 'Reported, but the test asserts it is absent'])
    stale_log = any(r.code.startswith('?') for r in reports_by_test.get(test_id, []))
    for a in assertions_by_test.get(test_id, []):
      if a.status == 'Conditional':
        rows.append(['Conditional', test_id, a.code, '', f'{Path(a.cpp_filepath).name}:{a.cpp_line} {a.test_name}',
                     ('Expect-absent check inside an if/else does not hold against this log'
                      if a.polarity == 'absent' else
                      'Expect-present check inside an if/else is not in this log') +
                     ' (the guarding condition may not be true in the gtest run)'])
      if a.status == 'Broken':
        rows.append(['Broken', test_id, a.code, '', f'{Path(a.cpp_filepath).name}:{a.cpp_line} {a.test_name}',
                     'Asserted present (not skipped), but not in the log' +
                     (' -- the log uses pre-renumbering ids, regenerate it first' if stale_log else '')])
    for (cpp, test_name), codes_ in _stale_skip_candidates(assertions_by_test.get(test_id, [])):
      rows.append(['Stale skip candidate', test_id, ', '.join(codes_), '', f'{Path(cpp).name} {test_name}',
                   'Skipped, but every findEvent check in it already holds; check its other assertions and un-skip'])
    unknown = defaultdict(int)
    for r in reports_by_test.get(test_id, []):
      if r.code.startswith('?'):
        unknown[r.code] += 1
    for code_name, count in sorted(unknown.items()):
      rows.append(['Unknown code', test_id, code_name, '', '',
                   f'{count} line(s); id not in events.json (log likely predates the code renumbering)'])
  for u in unparsed:
    rows.append(['Unparsed findEvent', u.test_id, '', '', f'{Path(u.cpp_filepath).name}:{u.cpp_line}', f'{u.reason}: {u.context}'])
  for test_id in sorted(missing_logs):
    rows.append(['Missing log', test_id, '', '', '', 'No <name>.log for this test'])
  sheet('Problems', ['Kind', 'Test', 'Code', 'Location', 'Cpp', 'Detail'], rows, [18, 55, 40, 50, 55, 90])

  # Blacklist entries (scripts/event_blacklist.txt) and what each one left out.
  sheet('Blacklist', ['Kind', 'Entry', 'Tests', 'Events dropped', 'Checks dropped'],
        list(blacklist_rows), [8, 60, 90, 14, 14])

  order = ['Summary', 'By test', 'By code', 'Problems', 'Blacklist']
  wb._sheets.sort(key=lambda ws: order.index(ws.title) if ws.title in order else len(order))
  wb.save(filepath)


def _test_status(test, reports_by_test, assertions_by_test, missing_logs):
  """Returns (status, reported, checked, not checked, expected-but-missing) for one test."""
  main = [r for r in reports_by_test.get(test.test_id, [])
          if r.scope == 'local' and r.severity in _main_severities]
  assertions = assertions_by_test.get(test.test_id, [])
  checked = [r for r in main if r.status == 'Checked']
  not_checked = [r for r in main if r.status != 'Checked']
  missing = [a for a in assertions if a.status in ('Pending', 'Broken')]
  problem = any(r.status == 'Contradiction' for r in main) or any(a.status == 'Broken' for a in assertions)
  if test.test_id in missing_logs:
    status = 'No log'
  elif problem:
    status = 'Problem'
  elif not main:
    status = 'No events reported'
  elif not test.cpp_filepaths:
    status = 'No cpp'
  elif not not_checked:
    status = 'All checked'
  elif checked:
    status = 'Partly checked'
  else:
    status = 'Not checked'
  return status, main, checked, not_checked, missing


def _stale_skip_candidates(assertions):
  by_test = defaultdict(list)
  for a in assertions:
    by_test[(a.cpp_filepath, a.test_name)].append(a)
  result = []
  for key, items in by_test.items():
    if not any(a.skipped for a in items):
      continue
    if all(a.status in ('Checked', 'Guard', 'Satisfied (skipped)', 'Alternative', 'Conditional') for a in items):
      if any(a.status == 'Satisfied (skipped)' for a in items):
        result.append((key, sorted({a.code for a in items})))
  return result


def _git_short_sha(dirpath):
  import subprocess
  try:
    return subprocess.run(['git', '-C', str(dirpath), 'rev-parse', '--short=10', 'HEAD'], capture_output=True,
                          text=True, check=True).stdout.strip()
  except (OSError, subprocess.CalledProcessError):
    return ''


def _build_info(hlc_repo):
  """Header parts naming what was tested: hlc commit/build, davtests branch/commit, run."""
  parts = []
  # CI names the commit of the build it tests; a local run reads it from the hlc checkout.
  hlc_sha = (os.environ.get('HLC_SHA') or '')[:10] or _git_short_sha(hlc_repo)
  build = os.environ.get('HLC_BUILD_NUMBER')
  if hlc_sha:
    parts.append(f'**hlc** `{hlc_sha}`' + (f' (build #{build})' if build else ''))
  branch = os.environ.get('DAVTESTS_BRANCH') or os.environ.get('GITHUB_REF_NAME')
  dav_sha = (os.environ.get('GITHUB_SHA') or '')[:10] or _git_short_sha(_workspace_dirpath)
  if dav_sha:
    parts.append(f'**davtests** `{branch}` `{dav_sha}`' if branch else f'**davtests** `{dav_sha}`')
  if os.environ.get('GITHUB_RUN_NUMBER'):
    parts.append(f'run #{os.environ["GITHUB_RUN_NUMBER"]}')
  return parts


def _short_path(path: str) -> str:
  return re.sub(r'^\$Source\d+/', '', path.replace('\\', '/'))


def _location(report) -> str:
  if not report.path:
    return ''
  text = _short_path(report.path)
  if report.line:
    text += f':{report.line}'
    if report.col:
      text += f':{report.col}'
  return text


def _md_escape(text: str, limit: int = 0) -> str:
  if limit and len(text) > limit:
    text = text[:limit - 3] + '...'
  return text.replace('|', '\\|').replace('\n', ' ')


def _cpp_names(test) -> str:
  return ', '.join(p.name for p in test.cpp_filepaths)


def _build_unchecked_worklist(tests, reports_by_test):
  """Per test with a cpp, every event of its own files that the cpp does not check yet."""
  out = []
  for test_id in sorted(tests, key=str.lower):
    test = tests[test_id]
    if not test.cpp_filepaths:
      continue
    unchecked = [r for r in reports_by_test.get(test_id, []) if r.scope == 'local' and r.severity in _main_severities and r.status == 'Not checked']
    if not unchecked:
      continue
    out.append(f'<details><summary><code>{_md_escape(_cpp_names(test))}</code> ({test_id}) -- '
               f'{len(unchecked)} not checked</summary>')
    out += ['', '| | Code | Location | Symbol |', '|---|---|---|---|']
    for r in unchecked:
      out.append(f'| {r.severity} | `{r.code}` [{r.prefix}{r.number}] | {_md_escape(_location(r))} | '
                 f'{_md_escape(r.symbol or "", 60)} |')
    out += ['', '</details>', '']
  if out:
    out = ['### Not checked, per cpp', '',
           'Events of each test\'s own files that its test_*.cpp has no `findEvent()` check for.', ''] + out
  return out


def _build_event_coverage_json(codes, tests, stats, reports_by_test, assertions_by_test, missing_logs):
  """The figures of summary.md's 'Event codes' table, every code's bucket, and the 'Not checked, per
  cpp' worklist, as data for the dashboards (davdash), which track them across builds."""
  buckets = _Counter(s['bucket'] for s in stats.values() if s['code'] is not None)
  defined = [s for s in stats.values() if s['code'] is not None]
  by_code = []
  for name, s in sorted(stats.items()):
    code = s['code']
    if code is None:
      continue
    by_code.append({
      'name': name, 'number': code.number, 'category': code.category, 'severity': code.severity,
      'bucket': s['bucket'],
      'localReports': s['local'], 'localTests': len(s['local_tests']),
      'externalReports': s['external'], 'externalTests': len(s['external_tests']),
      'presentChecks': s['present'], 'presentMatched': s['present_matched'],
      'presentSkipped': s['present_skipped'], 'absentChecks': s['absent'],
    })
  not_checked = []
  for test_id in sorted(tests, key=str.lower):
    test = tests[test_id]
    if not test.cpp_filepaths:
      continue
    for r in reports_by_test.get(test_id, []):
      if r.scope == 'local' and r.severity in _main_severities and r.status == 'Not checked':
        not_checked.append({
          'cpp': _cpp_names(test), 'test': test_id, 'severity': r.severity, 'code': r.code,
          'id': f'{r.prefix}{r.number}', 'location': _location(r), 'symbol': r.symbol or '',
        })
  # Per test (with a cpp, or reporting events): the events of its own files, and how many its cpp
  # checks -- the 'By test' sheet of report.xlsx. The goal is reported == checked for every test.
  by_test = []
  for test_id in sorted(tests, key=str.lower):
    test = tests[test_id]
    status, main, checked, _, _ = _test_status(test, reports_by_test, assertions_by_test, missing_logs)
    if test.cpp_filepaths or main:
      by_test.append({
        'test': test_id, 'cpp': _cpp_names(test), 'status': status,
        'reported': len(main), 'checked': len(checked),
      })
  # Per test with a cpp, every event either side knows of: each reported event (inLog), whether its
  # cpp checks it (inCpp), and each event the cpp expects that the log does not report.
  events = []
  for test_id in sorted(tests, key=str.lower):
    test = tests[test_id]
    if not test.cpp_filepaths:
      continue
    for r in reports_by_test.get(test_id, []):
      if r.scope == 'local' and r.severity in _main_severities:
        events.append({
          'test': test_id, 'severity': r.severity, 'code': r.code, 'id': f'{r.prefix}{r.number}',
          'location': _location(r), 'symbol': r.symbol or '', 'status': r.status,
          'inLog': True, 'inCpp': r.status == 'Checked',
        })
    for a in assertions_by_test.get(test_id, []):
      if a.status in ('Pending', 'Broken'):
        code = codes.get(a.code)
        location = f'{a.line}:{a.col}' if a.line and a.col else (str(a.line) if a.line else '')
        events.append({
          'test': test_id, 'severity': code.severity if code else '', 'code': a.code, 'id': '',
          'location': location, 'symbol': a.symbol or '', 'status': a.status,
          'inLog': False, 'inCpp': True, 'cppLine': f'{Path(a.cpp_filepath).name}:{a.cpp_line}',
        })
  return {
    'version': 1,
    'codes': {
      'defined': len(codes),
      'logged': buckets['Checked'] + buckets['Not checked'],
      'inCpp': sum(1 for s in defined if s['present'] or s['present_skipped'] or s['absent']),
      'checked': buckets['Checked'],
      'notChecked': buckets['Not checked'],
      'pending': buckets['Pending'],
      'dead': buckets['Dead'],
    },
    'byCode': by_code,
    'byTest': by_test,
    'events': events,
    'notChecked': not_checked,
  }


def _gtests(cpp_filepath) -> list[dict]:
  """The TEST/TEST_F/TEST_P cases of a test_*.cpp, in file order, with whether each is skipped
  (DISABLED_, a fixture whose SetUp skips, or GTEST_SKIP as its first statement)."""
  text = Path(cpp_filepath).read_text(encoding='utf-8', errors='replace')
  code, masked = _mask_cpp(text)
  regions = _find_regions(masked)
  fixture_skipped = set()
  for region in regions:
    if region.kind == 'function' and region.name in ('SetUpTestSuite', 'SetUp', 'SetUpTestCase') \
        and _first_statement_is_skip(code, region):
      cls = _innermost(regions, region.start, ('class',))
      if cls:
        fixture_skipped.add(cls.name)
  out = []
  for region in regions:
    if region.kind != 'test':
      continue
    name = region.name.split('.', 1)[-1]
    skipped = (region.fixture in fixture_skipped or name.startswith('DISABLED_')
               or region.fixture.startswith('DISABLED_') or _first_statement_is_skip(code, region))
    out.append({'name': region.name, 'skipped': skipped})
  return out


def _build_unit_tests_json(test_dirpath, tests, blacklisted, assertions_by_test):
  """Every test with a test_*.cpp (blacklisted ones too, flagged, without checks): its cpp files,
  their gtest cases, and the findEvent() checks made on its log. Tests not listed have no cpp.
  Checks on ignored codes are not listed (they are dropped before the join)."""
  def rel(p):
    try:
      return Path(p).resolve().relative_to(test_dirpath).as_posix()
    except ValueError:
      return Path(p).name

  cpps = {}
  out = {}
  for test_id, test in sorted({**tests, **blacklisted}.items(), key=lambda kv: kv[0].lower()):
    if not test.cpp_filepaths:
      continue
    for cpp in test.cpp_filepaths:
      if rel(cpp) not in cpps:
        cpps[rel(cpp)] = _gtests(cpp)
    checks = []
    for a in sorted(assertions_by_test.get(test_id, []), key=lambda a: (a.cpp_filepath, a.cpp_line)):
      checks.append({
        'gtest': a.test_name, 'cpp': rel(a.cpp_filepath), 'cppLine': a.cpp_line, 'code': a.code,
        'symbol': a.symbol or '', 'line': a.line, 'col': a.col, 'polarity': a.polarity,
        'skipped': a.skipped, 'status': a.status,
      })
    out[test_id] = {'cpps': [rel(c) for c in test.cpp_filepaths], 'blacklisted': test_id in blacklisted,
                    'checks': checks}
  return {'cpps': cpps, 'tests': out}


def _shown_severities(codes, ignored=()):
  """The counted severities that still have a code left once 'ignored' is taken out; a severity whose
  codes are all ignored (SNT) is not shown."""
  return [s for s in _main_severities
          if any(code.severity == s for name, code in codes.items() if name not in ignored)]


def _build_cpp_split(tests, reports_by_test, severities=_main_severities):
  """Events of the tests' own files, split by whether the test has a cpp: what the cpps would have
  to check against their logs, and how much of it they do."""
  shown = list(severities)
  rows = []
  for label, has_cpp in (('With a test_*.cpp', True), ('Without a test_*.cpp', False)):
    test_ids = [t for t in tests if bool(tests[t].cpp_filepaths) == has_cpp]
    local = [r for t in test_ids for r in reports_by_test.get(t, []) if r.scope == 'local' and r.severity in _main_severities]
    severities = _Counter(r.severity for r in local)
    checked = sum(1 for r in local if r.status == 'Checked')
    rows.append(f'| {label} | {len(test_ids)} | {len(local)} | '
                + ''.join(f'{severities.get(s, 0)} | ' for s in shown)
                + f'{checked if has_cpp else "-"} | {len(local) - checked} |')
  return ['| | Tests | Events in logs | ' + ''.join(f'{s} | ' for s in shown)
          + '\u2705 Checked | \U0001F7E1 Not checked |',
          '|---|---:|---:|' + '---:|' * len(shown) + '---:|---:|'] + rows + ['']


def _pct(n, d):
  return f'{(100.0 * n / d):.1f}%' if d else '-'


def _build_summary(mode, log_dirpath, codes, tests, stats, reports_by_test, assertions_by_test, unparsed, missing_logs,
                   build_info=None, coverage_by_test=None, ignored_codes=(), blacklist_rows=()):
  blacklisted_test_count = sum(len([t for t in row[2].split(', ') if t != '(no match)'])
                               for row in blacklist_rows if row[0] == 'Test')
  blacklisted_file_count = sum(1 for row in blacklist_rows if row[0] == 'File')
  buckets = defaultdict(int)
  for name, s in stats.items():
    if s['code'] is not None:
      buckets[s['bucket']] += 1

  local = [r for rs in reports_by_test.values() for r in rs if r.scope == 'local']
  main = [r for r in local if r.severity in _main_severities]
  notes = [r for r in local if r.severity in _note_severities]
  external = [r for rs in reports_by_test.values() for r in rs if r.scope == 'external']
  assertions = [a for as_ in assertions_by_test.values() for a in as_]
  by_status = lambda items: defaultdict(int, ((st, sum(1 for x in items if x.status == st)) for st in {x.status for x in items}))
  ms, ns, ast = by_status(main), by_status(notes), by_status(assertions)
  # The events a cpp can check: those of tests that have one. The overall row also counts tests
  # without a cpp, which no assertion can reach.
  main_with_cpp = [r for r in main if (r.test_id in tests) and tests[r.test_id].cpp_filepaths]
  checked_with_cpp = sum(1 for r in main_with_cpp if r.status == 'Checked')

  with_cpp = sum(1 for t in tests.values() if t.cpp_filepaths)
  no_cpp_reporting = sum(1 for t in tests.values()
                         if not t.cpp_filepaths and any(r.scope == 'local' and r.severity in _main_severities
                                                        for r in reports_by_test.get(t.test_id, [])))
  # Distinct (test, id) pairs, the same unit the Problems sheet lists.
  unknown = len({(r.test_id, r.code) for r in local + external if r.code.startswith('?')})
  stale = sum(len(_stale_skip_candidates(v)) for v in assertions_by_test.values())
  # The [COVERAGE] value scripts/coverage.py prints for each test, averaged over the tests that have one.
  coverages = list((coverage_by_test or {}).values())
  avg_coverage = sum(coverages) / len(coverages) if coverages else 0.0

  summary = [
    ('Mode', mode),
    ('Logs', str(log_dirpath)),
    ('Severities (main)', ', '.join(_shown_severities(codes)) + '  (NTE counted separately, INF excluded)'),
    ('Ignored codes', ', '.join(ignored_codes) or '-'),
    ('Excluded categories', ', '.join(_excluded_categories)),
    ('Blacklisted tests (not counted below)', blacklisted_test_count),
    ('Blacklisted files', f'{blacklisted_file_count} '
                          f'({sum(row[3] for row in blacklist_rows if row[0] == "File")} events, '
                          f'{sum(row[4] for row in blacklist_rows if row[0] == "File")} checks dropped)'),
    ('Event codes (events.json)', len(codes)),
    ('  Checked', buckets['Checked']),
    ('  Not checked (reported, no test checks it)', buckets['Not checked']),
    ('  Pending', buckets['Pending']),
    ('  Dead', buckets['Dead']),
    ('Tests', len(tests)),
    ('  With cpp', with_cpp),
    ('  Without cpp but reporting events', no_cpp_reporting),
    ('  Missing log', len(missing_logs)),
    ('Local diagnostics (main)', len(main)),
    ('  Checked', f'{ms["Checked"]} ({_pct(ms["Checked"], len(main))})'),
    ('  Not checked', ms['Not checked']),
    ('  Satisfied while skipped', ms['Satisfied (skipped)']),
    ('  Contradiction', ms['Contradiction']),
    ('Local notes (NTE)', f'{len(notes)} (checked {ns["Checked"]}, not checked {ns["Not checked"]})'),
    ('External diagnostics (excluded)', len(external)),
    ('Assertions (findEvent)', len(assertions)),
    ('  Checked', ast['Checked']),
    ('  Pending (skipped)', ast['Pending']),
    ('  Broken', ast['Broken']),
    ('  Alternative', ast['Alternative']),
    ('  Guard', ast['Guard']),
    ('  Contradiction', ast['Contradiction']),
    ('  Conditional (inside if/else, does not hold here)', ast['Conditional']),
    ('  Satisfied while skipped', ast['Satisfied (skipped)']),
    ('  Stale skip candidates (TESTs)', stale),
    ('  Unparsed findEvent calls', len(unparsed)),
    ('Unknown event ids in logs (test, id pairs)', unknown),
    ('HLDB coverage (average per test)', f'{avg_coverage:.1f}% over {len(coverages)} tests' if coverages else '-'),
  ]

  # Markdown for the job summary. Emoji are written as escapes to keep this file ASCII.
  ok, warn, todo, dead = '\u2705', '\U0001F7E1', '\U0001F535', '\u26AB'
  orange, white, fail = '\U0001F7E0', '\u26AA', '\u274C'
  num = lambda n: f'{n:,}'

  statuses = defaultdict(int)
  for test in tests.values():
    statuses[_test_status(test, reports_by_test, assertions_by_test, missing_logs)[0]] += 1
  reporting = sum(statuses[s_] for s_ in ('All checked', 'Partly checked', 'Not checked', 'No cpp', 'Problem'))
  reporting_with_cpp = reporting - statuses['No cpp']
  exercised = len(codes) - buckets['Dead']

  bucket_names = ['Checked', 'Not checked', 'Pending', 'Dead']
  by_stage = defaultdict(lambda: defaultdict(int))
  for name, entry in stats.items():
    code = entry['code']
    if code is None:
      continue
    stage = code.category if code.category in ('Comp', 'Elab', 'Cmd', 'Pp', 'Lib', 'Parse', 'Dev') else 'Other'
    by_stage[stage][entry['bucket']] += 1
  stage_order = sorted((st for st in by_stage if st != 'Other'), key=lambda st: -sum(by_stage[st].values()))
  if 'Other' in by_stage:
    stage_order.append('Other')

  defined = {n: e for n, e in stats.items() if e['code'] is not None}
  logged = buckets['Checked'] + buckets['Not checked']
  in_cpp = sum(1 for e in defined.values() if e['present'] or e['present_skipped'] or e['absent'])

  lines = ['## Event Coverage', '']
  if build_info:
    lines += [' \u00b7 '.join(build_info), '']
  lines += [
    f'Only events from each test\'s own source files are counted ({", ".join(_shown_severities(codes))}). Library files '
    '(UVM/OVM), INF/NTE messages'
    + (f', ignored codes ({", ".join(f"`{c}`" for c in sorted(ignored_codes))})' if ignored_codes else '')
    + f' and the {", ".join(_excluded_categories)} categories are left out.'
    + (f' Blacklisted testcases ({blacklisted_test_count}) and files ({blacklisted_file_count}) '
       '(`scripts/event_blacklist.txt`) are left out too.' if blacklist_rows else ''), '',
    '### Event codes', '',
    f'| | Codes | % of {len(codes)} |',
    '|---|---:|---:|',
    f'| Event codes defined in HLC | {len(codes)} | |',
    f'| Event codes produced in HLC logs | {logged} | {_pct(logged, len(codes))} |',
    f'| Event codes used in CPP test files | {in_cpp} | {_pct(in_cpp, len(codes))} |',
    f'| **Event codes produced in HLC logs and confirmed by a CPP test** | **{buckets["Checked"]}** | '
    f'**{_pct(buckets["Checked"], len(codes))}** |',
    f'| Event codes not seen in any log or CPP test file | {buckets["Dead"]} | {_pct(buckets["Dead"], len(codes))} |',
    '',
    '### Events in logs and tests', '',
    '| | Value | % |',
    '|---|---:|---:|',
    f'| Events reported across all HLC log files, checked by CPP | {num(ms["Checked"])} / {num(len(main))} | '
    f'{_pct(ms["Checked"], len(main))} |',
    f'| Events of tests with a test_*.cpp, checked by that CPP | {num(checked_with_cpp)} / '
    f'{num(len(main_with_cpp))} | {_pct(checked_with_cpp, len(main_with_cpp))} |',
    f'| Tests whose every logged event is confirmed by their CPP test | {num(statuses["All checked"])} / '
    f'{num(reporting)} | {_pct(statuses["All checked"], reporting)} |',
    f'| Tests with a test_*.cpp whose every logged event it confirms | {num(statuses["All checked"])} / '
    f'{num(reporting_with_cpp)} | {_pct(statuses["All checked"], reporting_with_cpp)} |',
    '',
  ] + _build_cpp_split(tests, reports_by_test, _shown_severities(codes)) + [
    '<details><summary><b>Event codes by compiler stage</b></summary>', '',
    f'| Stage | Codes | {ok} Logged and confirmed | {warn} Logged, not confirmed | {todo} Expected by CPP, not logged '
    f'| {dead} Not seen anywhere |',
    '|---|---:|---:|---:|---:|---:|',
  ]
  for stage in stage_order:
    counts = by_stage[stage]
    lines.append(f'| {stage} | {sum(counts.values())} | ' + ' | '.join(str(counts[b]) for b in bucket_names) + ' |')
  lines += [
    f'| **Total** | **{len(codes)}** | ' + ' | '.join(f'**{buckets[b]}**' for b in bucket_names) + ' |',
    '',
    '| | Meaning |',
    '|---|---|',
    f'| {ok} **Logged and confirmed** | HLC produces it in a log, and that test\'s CPP file checks it |',
    f'| {warn} **Logged, not confirmed** | HLC produces it in a log, but no CPP file checks it |',
    f'| {todo} **Expected by CPP, not logged** | A CPP file expects it, but HLC does not produce it yet |',
    f'| {dead} **Not seen anywhere** | Not in any log, and no CPP file expects it |',
    '',
    '</details>',
    '',
    '### Tests', '',
    '| Status | Tests |',
    '|---|---:|',
    f'| {ok} Every logged event confirmed by its CPP file | {num(statuses["All checked"])} |',
    f'| {warn} Some logged events confirmed by its CPP file | {num(statuses["Partly checked"])} |',
    f'| {orange} Has a CPP file, but it confirms no logged event | {num(statuses["Not checked"])} |',
    f'| {white} No CPP file, but events in its log | {num(statuses["No cpp"])} |',
    f'| {fail} CPP file and log disagree | {num(statuses["Problem"])} |',
    f'| No counted events (clean log, or only library / ignored events) | {num(statuses["No events reported"])} |',
    f'| {fail} No log file | {num(statuses["No log"])} |',
    f'| **Total** | **{num(len(tests))}** |',
    '',
  ]
  if blacklist_rows:
    lines += [
      f'<details><summary><b>Blacklist ({len(blacklist_rows)} entries)</b></summary>', '',
      'From `scripts/event_blacklist.txt`. A blacklisted test is not counted at all; a blacklisted file\'s events, '
      'and the cpp checks on them, are not counted.', '',
      '| Kind | Entry | Tests | Events dropped | Checks dropped |',
      '|---|---|---|---:|---:|',
    ]
    for kind, entry, test_ids, events, checks in blacklist_rows:
      lines.append(f'| {kind} | `{_md_escape(entry)}` | {_md_escape(test_ids, 200)} | {events} | {checks} |')
    lines += ['', '</details>', '']
  if coverages:
    lines += [
      '### HLDB coverage', '',
      'How much of each test\'s source code is represented in the HLDB design, averaged over all tests.', '',
      '| | Value |',
      '|---|---:|',
      f'| **Average HLDB coverage** | **{avg_coverage:.1f}%** |',
      f'| Tests measured | {num(len(coverages))} |',
      '',
    ]
  worklist = _build_unchecked_worklist(tests, reports_by_test)
  if worklist:
    lines += ['<details><summary><b>Not checked, per cpp</b></summary>', ''] + worklist[2:] + ['</details>', '']

  lines += [f'Full per-test and per-code detail: `report.xlsx` in the run\'s Summary artifact.', '']
  return summary, '\n'.join(lines)


# --------------------------------------------------------------------------------------------------
# Main
# --------------------------------------------------------------------------------------------------

def _main():
  parser = argparse.ArgumentParser(description='Report which diagnostics davtests reports and asserts.')
  parser.add_argument('--hlc-repo', dest='hlc_repo', default=str(_workspace_dirpath.parent / 'hlc'),
                      help='Path to the hlc repository, for the commit named in the report header when '
                           'HLC_SHA is not set (local runs).')
  parser.add_argument('--events-json', dest='events_json',
                      default=str(_workspace_dirpath / 'build' / 'share' / 'hldb' / 'events.json'),
                      help='The event table of the hlc install (share/hldb/events.json); defaults to that of the '
                           'install build/ points at.')
  parser.add_argument('--test-dirpath', dest='test_dirpath', default=str(_workspace_dirpath / 'hlc'),
                      help='Directory holding the .hlc files and test_*.cpp files.')
  parser.add_argument('--log-dirpath', dest='log_dirpath', default=None,
                      help='Directory holding <test_id>/<name>.log; defaults to --test-dirpath (goldens). '
                           'Point it at a regression output directory for fresh mode.')
  parser.add_argument('--regression-archives', dest='regression_archives', nargs='+', default=None,
                      help='Regression shard artifacts (Regression_*.zip, glob patterns allowed) to read the logs '
                           'from instead of --log-dirpath (fresh mode, as in CI).')
  parser.add_argument('--output-dirpath', dest='output_dirpath', default=os.getcwd(),
                      help='Where report.xlsx and summary.md are written (default: current directory).')
  parser.add_argument('--filter', default=None, help='Regex on test id to restrict the run.')
  parser.add_argument('--external-pattern', dest='external_pattern', default=_default_external_pattern,
                      help='Regex on a source path marking third-party library files.')
  parser.add_argument('--blacklist-file', dest='blacklist_file', default=str(_this_dirpath / 'event_blacklist.txt'),
                      help='Testcases and source files to leave out (see event_blacklist.txt). Pass an empty string '
                           'to blacklist nothing.')
  parser.add_argument('--ignore-file', dest='ignore_file', default=str(_this_dirpath / 'ignored_events.txt'),
                      help='File listing event codes to leave out of the report, one name per line. '
                           'Pass an empty string to ignore nothing.')
  parser.add_argument('--jobs', type=int, default=os.cpu_count() or 1, help='Worker processes.')
  args = parser.parse_args()
  # The summary contains emoji; do not depend on the console code page (cp1252 on Windows).
  sys.stdout.reconfigure(encoding='utf-8', errors='replace')

  hlc_repo = Path(args.hlc_repo).resolve()
  test_dirpath = Path(args.test_dirpath).resolve()
  log_dirpath = Path(args.log_dirpath).resolve() if args.log_dirpath else test_dirpath
  output_dirpath = Path(args.output_dirpath).resolve()
  output_dirpath.mkdir(parents=True, exist_ok=True)
  mode = 'golden' if log_dirpath == test_dirpath else 'fresh'
  filter_re = re.compile(args.filter) if args.filter else None

  events_filepath = Path(args.events_json).resolve()
  # How the logs are split into events (log_parser.py); read before the logs are.
  specs = log_parser.load_event_specs(events_filepath)

  if args.regression_archives:
    import glob
    archives = sorted({str(Path(p).resolve()) for pattern in args.regression_archives for p in glob.glob(pattern)})
    if not archives:
      raise FileNotFoundError(f'No regression archives match {args.regression_archives}')
    log_dirpath = output_dirpath / 'logs'
    log_dirpath.mkdir(parents=True, exist_ok=True)
    with multiprocessing.Pool(max(1, min(args.jobs, len(archives)))) as pool:
      for archive, count in pool.imap_unordered(_extract_regression_archive,
                                                [(a, str(log_dirpath), specs) for a in archives]):
        print(f'Extracted {count} logs from {Path(archive).name}', flush=True)
    mode = f'fresh ({len(archives)} regression shard(s))'

  codes = _load_code_table(events_filepath)
  # Logs and cpp files are read against the full table; ignored codes are dropped afterwards.
  code_by_number = {c.number: c for c in codes.values()}
  all_code_names = set(codes)
  ignored = _load_ignore_list(Path(args.ignore_file)) if args.ignore_file else set()
  for name in sorted(ignored - all_code_names):
    print(f'Warning: ignored code {name} is not in events.json', flush=True)
  ignored_listed = sorted(ignored & all_code_names)
  excluded = {name for name, code in codes.items() if code.category in _excluded_categories}
  ignored = ignored | excluded
  codes = {name: code for name, code in codes.items() if name not in ignored}
  shown_severities = _shown_severities(codes)
  print(f'Codes: {len(codes)} ({len(ignored_listed)} ignored, {len(excluded)} in excluded categories '
        f'{", ".join(_excluded_categories)})', flush=True)

  tests = _scan_tests(test_dirpath, filter_re)
  print(f'Tests: {len(tests)}', flush=True)

  # Blacklisted testcases are left out before anything is read for them; blacklisted files are
  # applied once the logs and checks are in (_drop_blacklisted_files).
  test_patterns, file_patterns = (_load_blacklist(Path(args.blacklist_file)) if args.blacklist_file else ([], []))
  blacklisted_tests = {p: sorted(t for t in tests if fnmatch.fnmatchcase(t, p)) for p in test_patterns}
  blacklisted_cases = {}   # still listed in event_coverage.json's unitTests, without checks
  for test_ids in blacklisted_tests.values():
    for test_id in test_ids:
      if test_id in tests:
        blacklisted_cases[test_id] = tests.pop(test_id)
  for p, test_ids in blacklisted_tests.items():
    if not test_ids:
      print(f'Warning: blacklisted test {p} matches no test', flush=True)
  print(f'Blacklisted tests: {sum(len(v) for v in blacklisted_tests.values())}, '
        f'file entries: {len(file_patterns)}', flush=True)

  links = _link_cpp(test_dirpath, tests)
  print(f'Cpp files: {len(links)}', flush=True)

  missing_logs = set()
  log_jobs = []
  for test in tests.values():
    log_filepath = _find_log(log_dirpath, test)
    if log_filepath is None:
      missing_logs.add(test.test_id)
    else:
      log_jobs.append((test, log_filepath, code_by_number, specs, args.external_pattern, _workspace_dirpath))

  cpp_jobs =[(targets, str(cpp), all_code_names) for targets, cpp in links]

  reports_by_test = {}
  coverage_by_test = {}
  assertions_by_test = defaultdict(list)
  unparsed = []
  with multiprocessing.Pool(max(1, args.jobs)) as pool:
    for test_id, reports, coverage in pool.imap_unordered(_parse_log, log_jobs, chunksize=16):
      # A severity whose codes are all ignored (SNT) is dropped too, so an unknown code of that
      # severity (an old-format log) does not slip through. INF events are kept so that an INF code
      # a log shows counts as logged (see _info_severities); the per-event tables count only
      # _main_severities.
      reports_by_test[test_id] = [r for r in reports if r.code not in ignored
                                  and (r.severity in shown_severities or r.severity in _note_severities
                                       or r.severity in _info_severities)]
      if coverage is not None:
        coverage_by_test[test_id] = coverage
    print(f'Logs parsed: {len(reports_by_test)}', flush=True)

    aid = 0
    for targets, cpp, items, bad in pool.imap_unordered(_scan_cpp, cpp_jobs, chunksize=8):
      unparsed.extend(bad)
      owner_by_fixture = _fixture_targets(Path(cpp), tests) if len(targets) > 1 else {}
      for item in _drop_ignored(items, ignored):
        owner = owner_by_fixture.get(item['test_name'].split('.', 1)[0])
        for test_id in ([owner] if owner in targets else targets):
          aid += 1
          assertions_by_test[test_id].append(Assertion(
            aid=aid, test_id=test_id, cpp_filepath=cpp, cpp_line=item['cpp_line'], test_name=item['test_name'],
            code=item['code'], symbol=item['symbol'], line=item['line'], col=item['col'],
            polarity=item['polarity'], skipped=item['skipped'], source=item['source'],
            group=item['group'], conditional=item['conditional']))
  _regroup(assertions_by_test)
  blacklisted_files = _drop_blacklisted_files(file_patterns, reports_by_test, assertions_by_test)
  for p, hit in blacklisted_files.items():
    if not hit['events']:
      print(f'Warning: blacklisted file {p} matches no event', flush=True)
  print(f'Assertions: {sum(len(v) for v in assertions_by_test.values())}, unparsed: {len(unparsed)}', flush=True)

  _join(tests, reports_by_test, assertions_by_test)
  all_reports = [r for rs in reports_by_test.values() for r in rs]
  all_assertions = [a for as_ in assertions_by_test.values() for a in as_]
  stats = _code_buckets(codes, all_reports, all_assertions)

  # One row per blacklist entry: kind, entry, tests matched, events dropped, checks dropped.
  blacklist_rows = [['Test', p, ', '.join(test_ids) or '(no match)', '', ''] for p, test_ids in blacklisted_tests.items()]
  blacklist_rows += [['File', f'file:{p}', ', '.join(sorted(hit['tests'])) or '(no match)', hit['events'], hit['checks']]
                     for p, hit in blacklisted_files.items()]

  build_info = _build_info(hlc_repo)
  summary_rows, summary_md = _build_summary(mode, log_dirpath, codes, tests, stats, reports_by_test,
                                            assertions_by_test, unparsed, missing_logs, build_info,
                                            coverage_by_test, ignored_listed, blacklist_rows)
  (output_dirpath / 'summary.md').write_text(summary_md + '\n', encoding='utf-8')
  event_coverage_json = _build_event_coverage_json(codes, tests, stats, reports_by_test, assertions_by_test,
                                                   missing_logs)
  _link_cpp(test_dirpath, blacklisted_cases)
  event_coverage_json['unitTests'] = _build_unit_tests_json(test_dirpath, tests, blacklisted_cases, assertions_by_test)
  (output_dirpath / 'event_coverage.json').write_text(json.dumps(event_coverage_json, indent=1) + '\n', encoding='utf-8')
  _write_xlsx(output_dirpath / 'report.xlsx', codes, tests, stats, reports_by_test, assertions_by_test,
              unparsed, missing_logs, summary_rows, blacklist_rows)

  step_summary = os.environ.get('GITHUB_STEP_SUMMARY')
  if step_summary:
    with open(step_summary, 'a', encoding='utf-8') as strm:
      strm.write(summary_md + '\n')

  print(summary_md)
  print(f'Wrote {output_dirpath / "report.xlsx"}')
  return 0


def _drop_ignored(items, ignored):
  # A check on an ignored code is dropped. So is every other member of its any-of group: the
  # ignored member may be the one the log satisfies, and the rest alone would look broken.
  dropped_groups = {item['group'] for item in items if item['group'] and item['code'] in ignored}
  return [item for item in items if item['code'] not in ignored and item['group'] not in dropped_groups]


def _regroup(assertions_by_test):
  # Group ids are only unique within one cpp scan; renumber them per test so they cannot collide.
  for assertions in assertions_by_test.values():
    remap = {}
    for a in assertions:
      if a.group:
        original = (a.cpp_filepath, a.group)
        a.group = remap.setdefault(original, len(remap) + 1)


if __name__ == '__main__':
  sys.exit(_main())
