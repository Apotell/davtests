#!/usr/bin/env python3
"""covsite.py - build the IEEE 1800-2023 coverage pages of davtests (GitHub Pages).

Two kinds of input:

  chapters/chapter-N/report.yaml   the judgment, kept in the repository: one row per requirement
                                   of the clause, its status, the programs that assert it, and the
                                   findings behind it (each finding names its davtests issue)
  input/                           one regression run of the hlc workflow, not committed; filled by
                                   `covsite.py fetch`:
    summary/                         the run's Summary artifact (env.json, events.json,
                                     event_coverage.json, regression.csv, ...)
    cpp_tests/<shard>/LastTest.log   the run's C++ test logs (gtest output of every test program)
    meta.json                        versions, commits and dates of davtests, HLC and HLDB
    issues.json                      the davtests issues (number, title, state, labels)

Every count on the pages is computed from these; none is typed by hand.

Commands:
  fetch --run-id ID          download the Summary and C++ test artifacts of a hlc workflow run
  fetch --summary P --cpp-tests D
                             use artifacts already on disk (a zip or a folder each)
  fetch --issues             refresh only input/issues.json
  validate [-c N ...]        check every chapter (or the named ones); exit 1 on an error
  build                      validate, then write the MkDocs sources and run `mkdocs build`
  serve                      build, then `mkdocs serve` (local preview)
  publish [--push]           build, then commit the site to the gh-pages branch (and push it)

fetch uses the GitHub CLI: `gh` on PATH, or the executable the GH environment variable names. Versions and dates of HLC and HLDB need read access to those
repositories; without it the pages show what the run's env.json records.
Needs Python 3.8+ and the packages of docs/coverage/requirements.txt.
"""
import argparse, base64, collections, datetime, fnmatch, html, json, os, re, shutil, subprocess, sys, zipfile
from pathlib import Path

try:
    import yaml
    import markdown as mdlib
except ImportError:
    sys.exit('PyYAML or Markdown is missing: pip install -r docs/coverage/requirements.txt')

ROOT = Path(__file__).resolve().parent.parent          # docs/coverage
REPO = ROOT.parent.parent                             # the davtests checkout
CHAPTERS = ROOT / 'chapters'
BUILD = ROOT / 'build'
INPUT = ROOT / 'input'
DAVTESTS = 'Apotell/davtests'

STATUSES = ['Supported', 'Partially supported', 'Not supported', 'Not tested', 'Not applicable', 'UNVERIFIED']
# The "Partially" columns count every requirement that is neither supported nor informative.
PARTIAL = ('Partially supported', 'Not supported', 'Not tested', 'UNVERIFIED')
FID = re.compile(r'\b(BUG|TEST|OBS)-(\d+)\b')


# ---------------------------------------------------------------- small helpers

def jload(p, default=None):
    if not p.exists():
        return default
    with open(p, encoding='utf-8') as f:
        return json.load(f)


def jsave(p, obj):
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(json.dumps(obj, indent=1) + '\n', encoding='utf-8')


def yload(p):
    with open(p, encoding='utf-8') as f:
        return yaml.safe_load(f) or {}


def ckey(c):
    n = [int(x) for x in re.findall(r'\d+', str(c or ''))]
    return n or [9999]


def as_list(v):
    if v is None:
        return []
    return v if isinstance(v, list) else [v]


def esc(s):
    return html.escape(str(s), quote=True)


def inline(s):
    """One line of markdown (code spans, links, emphasis) as HTML, without the paragraph."""
    s = str(s or '').strip()
    if not s:
        return ''
    h = mdlib.markdown(s)
    h = re.sub(r'^<p>(.*)</p>$', r'\1', h.strip(), flags=re.S)
    return h.replace('\n', ' ')


def anchor(name):
    return re.sub(r'[^a-z0-9]+', '-', str(name).lower()).strip('-')


def private_patterns():
    pats = []
    p = ROOT / 'tools' / 'private_terms.txt'
    if p.exists():
        for line in p.read_text(encoding='utf-8').splitlines():
            line = line.strip()
            if line and not line.startswith('#'):
                pats.append(re.compile(line))
    return pats


def gh(*args, check=True):
    """Run the GitHub CLI; return its stdout, or None when it fails and check is False."""
    env = dict(os.environ)
    # A conda environment points SSL_CERT_FILE at its own CA bundle, which gh (Go) then uses instead of
    # the system store: behind a TLS-inspecting proxy or antivirus, certificate checks fail.
    if '__CONDA_OPENSSL_CERT_FILE_SET' in env:
        env.pop('SSL_CERT_FILE', None)
    r = subprocess.run([os.environ.get('GH', 'gh')] + list(args), capture_output=True, text=True, encoding='utf-8', env=env)
    if r.returncode != 0:
        if check:
            sys.exit('gh %s failed: %s' % (' '.join(args), r.stderr.strip()))
        return None
    return r.stdout


# ---------------------------------------------------------------- html tables

def html_table(cls, head, rows, top=None, bottom=None, sortable=True, attrs=''):
    """A table that scrolls in its own box: the header row (and the totals rows top and bottom)
    stay in place vertically; the first columns stay in place horizontally (CSS class)."""
    L = ['<div class="cov-wrap">', '<table class="cov %s%s" %s>' % (cls, ' sortable' if sortable else '', attrs), '<thead>']
    L.append('<tr data-sort-method="thead">' + ''.join('<th>%s</th>' % h for h in head) + '</tr>')
    if top:
        L.append('<tr class="total" data-sort-method="none">' + ''.join('<td>%s</td>' % c for c in top) + '</tr>')
    L.append('</thead>', )
    L.append('<tbody>')
    for r in rows:
        L.append('<tr>' + ''.join('<td>%s</td>' % c for c in r) + '</tr>')
    L.append('</tbody>')
    if bottom:
        L.append('<tfoot><tr class="total">' + ''.join('<td>%s</td>' % c for c in bottom) + '</tr></tfoot>')
    L.append('</table>')
    L.append('</div>')
    return '\n'.join(L) + '\n'


def num(n):
    """A count cell: empty for zero, so the eye goes to what is there."""
    return str(n) if n else ''


# ---------------------------------------------------------------- the regression run

class Run:
    """One regression run of the hlc workflow, read from input/."""

    def __init__(self):
        s = INPUT / 'summary'
        self.ok = (s / 'env.json').exists()
        self.env = jload(s / 'env.json', {})
        self.meta = jload(INPUT / 'meta.json', {})
        self.issues = {i['number']: i for i in jload(INPUT / 'issues.json', [])}
        self.have_issues = (INPUT / 'issues.json').exists()
        ev = jload(s / 'events.json', {})
        self.events = sorted(ev.get('events', []), key=lambda e: e['code'])
        self.prefix = {}
        for c in ev.get('categories', []):
            self.prefix[c['name']] = c.get('prefix', '')
        cov = jload(s / 'event_coverage.json', {}).get('unitTests', {})
        self.cpps = cov.get('cpps', {})
        self.unit = cov.get('tests', {})
        self.names = self.regression_names(s / 'regression.csv')
        self.results = self.gtest_results()
        self.sha = self.env.get('GITHUB_SHA', 'master')

    @staticmethod
    def regression_names(p):
        """Test names of regression.csv, a table of '|'-separated cells with a TESTNAME column."""
        names, col = [], None
        if p.exists():
            for line in p.read_text(encoding='utf-8', errors='replace').splitlines():
                if not line.startswith('|'):
                    continue
                cells = [c.strip() for c in line.strip().strip('|').split('|')]
                if col is None:
                    if 'TESTNAME' in cells:
                        col = cells.index('TESTNAME')
                    continue
                if len(cells) > col and cells[col] and cells[col] not in names:
                    names.append(cells[col])
        return sorted(names, key=str.lower)

    def gtest_results(self):
        """Per test (regression name): the set of passed, failed and skipped gtest cases, from the
        ctest logs. A program that crashed leaves its remaining cases unreported (counted failed)."""
        out = collections.defaultdict(lambda: {'PASS': set(), 'FAIL': set(), 'SKIPPED': set(), 'ran': False})
        for log in sorted((INPUT / 'cpp_tests').glob('*/LastTest.log')):
            test = None
            for line in log.read_text(encoding='utf-8', errors='replace').splitlines():
                m = re.match(r'^Directory: .*?/hlc/(.+?)\s*$', line)
                if m:
                    test = m.group(1)
                    out[test]['ran'] = True
                    continue
                if test is None:
                    continue
                m = re.match(r'^\[\s+(OK|FAILED|SKIPPED)\s+\] (\S+?\.\S+?)(?: \(\d+ ms\))?\s*$', line)
                if m:
                    st = {'OK': 'PASS', 'FAILED': 'FAIL', 'SKIPPED': 'SKIPPED'}[m.group(1)]
                    out[test][st].add(m.group(2))
        return out

    def counts(self, test):
        """(T, P, F, S) of a test program, or None when it has no C++ test."""
        info = self.unit.get(test)
        cases = set()
        if info:
            for c in info.get('cpps', []):
                cases.update(g['name'] for g in self.cpps.get(c, []))
        r = self.results.get(test)
        if not cases and not r:
            return None
        if r:
            cases |= r['PASS'] | r['FAIL'] | r['SKIPPED']
            p, s = len(r['PASS']), len(r['SKIPPED'] - r['PASS'])
            f = len(cases) - p - s
        else:
            p = f = s = 0          # not in the C++ test logs: not run
        return len(cases), p, f, s

    def asserted_events(self, test):
        """Event names a test's findEvent() checks expect to be reported."""
        info = self.unit.get(test) or {}
        return sorted({c['code'] for c in info.get('checks', []) if c.get('polarity') == 'present'}, key=str.lower)

    def chapter_tests(self, n):
        pre = 'Google/chapter-%d/' % n
        return [t for t in self.names if t.startswith(pre)]

    def issue_link(self, num_):
        i = self.issues.get(num_)
        text = '#%d %s' % (num_, i['title']) if i else '#%d' % num_
        return '<a href="https://github.com/%s/issues/%d">%s</a>' % (DAVTESTS, num_, esc(text))

    def open_issue(self, num_):
        i = self.issues.get(num_)
        return (not self.have_issues) or (i is not None and i.get('state', 'OPEN').upper() == 'OPEN')

    def chapter_open_issues(self, n):
        lab = 'chapter-%d' % n
        return [i for i in self.issues.values()
                if i.get('state', '').upper() == 'OPEN' and lab in [l['name'] if isinstance(l, dict) else l for l in i.get('labels', [])]]


def repo_link(path, sha, label, tree=True):
    return '<a href="https://github.com/%s/%s/%s/%s">%s</a>' % (DAVTESTS, 'tree' if tree else 'blob', sha, path, esc(label))


def link_programs(h, ch, sha):
    """Links the chapter's test program names that appear in a piece of HTML (outside links)."""
    rx = getattr(ch, '_program_rx', None)
    if rx is None:
        names = sorted(ch.paths, key=len, reverse=True)
        rx = ch._program_rx = re.compile(r'(?<![\w.\-/])(%s)(?![\w\-])' % '|'.join(map(re.escape, names))) if names else False
    if not rx:
        return h
    out, in_link = [], 0
    for part in re.split(r'(<[^>]+>)', h):
        if part.startswith('<'):
            if re.match(r'<a[\s>]', part):
                in_link += 1
            elif part == '</a>':
                in_link = max(0, in_link - 1)
            out.append(part)
        elif in_link:
            out.append(part)
        else:
            out.append(rx.sub(lambda m: repo_link('hlc/Google/chapter-%d/%s' % (ch.n, ch.paths[m.group(1)]), sha, m.group(1)), part))
    return ''.join(out)


def source_of(test):
    """Repository path of a test's source: the one file its .hlc compiles, else its -wd folder."""
    d = REPO / 'hlc' / test
    hlcs = sorted(d.glob('*.hlc')) if d.is_dir() else []
    if not hlcs:
        return None, True
    args = hlcs[0].read_text(encoding='utf-8', errors='replace').split()
    wd = None
    for i, a in enumerate(args):
        if a == '-wd' and i + 1 < len(args):
            wd = (d / args[i + 1]).resolve()
            break
    if wd is None:
        return None, True
    try:
        rel = wd.relative_to(REPO.resolve()).as_posix()
    except ValueError:
        return None, True
    files = [a for a in args if re.search(r'\.(s?vh?|v|sv|svh|vh)$', a) and not a.startswith(('-', '+'))]
    if len(files) == 1 and (wd / files[0]).is_file():
        return rel + '/' + files[0], False
    return rel, True


# ---------------------------------------------------------------- one chapter

class Chapter:
    def __init__(self, d):
        self.dir = d
        self.n = int(d.name.split('-')[1])
        self.report = yload(d / 'report.yaml') if (d / 'report.yaml').exists() else None
        self.folder = REPO / 'hlc' / 'Google' / ('chapter-%d' % self.n)
        # A test program is a folder holding a test_*.cpp, at any depth under the chapter folder. A report
        # names it by its folder path, its folder name, or its test file's name without "test_": the
        # suite has been reorganized since some reports were written, and all three stay valid.
        self.paths = {}
        if self.folder.is_dir():
            for cpp in sorted(self.folder.rglob('test_*.cpp')):
                rel = cpp.parent.relative_to(self.folder).as_posix()
                for key in (rel, cpp.parent.name, cpp.stem[len('test_'):]):
                    self.paths.setdefault(key, rel)
        self.names = sorted(self.paths)
        self._tests = {}

    def tests(self, name):
        """(test file path relative to the repository, {case: line}) of a program, or None."""
        if name not in self.paths:
            return None
        if name not in self._tests:
            folder = self.folder / self.paths[name]
            cpps = sorted(folder.glob('test_*.cpp'))
            cases = {}
            for cpp in cpps[:1]:
                for i, line in enumerate(cpp.read_text(encoding='utf-8', errors='replace').splitlines(), 1):
                    m = re.match(r'\s*TEST(?:_F|_P)?\s*\(\s*(\w+)\s*,\s*(\w+)\s*\)', line)
                    if m:
                        cases.setdefault(m.group(2), i)
                        cases.setdefault('%s.%s' % (m.group(1), m.group(2)), i)
            self._tests[name] = (cpps[0].relative_to(REPO).as_posix() if cpps else None, cases)
        return self._tests[name]

    def r(self, key, default=None):
        return (self.report or {}).get(key, default)

    def findings(self):
        return {f['id']: f for f in self.r('findings', []) if isinstance(f, dict) and 'id' in f}

    def inside(self, clause):
        c = str(clause)
        return c == str(self.n) or c.startswith('%d.' % self.n)

    def requirement_counts(self):
        inside = collections.Counter()
        for q in self.r('requirements', []):
            if not q.get('outside_clause'):
                inside[q.get('status')] += 1
        return inside

    def expand(self, entry):
        """Folders (relative to the chapter folder) an asserted-by entry stands for (a name or a glob)."""
        if entry in self.paths:
            return [self.paths[entry]]
        if '*' in entry or '?' in entry:
            return sorted({self.paths[n] for n in self.names if fnmatch.fnmatchcase(n, entry)})
        return []

    def issues_of(self, q):
        """Issue numbers behind a requirement: its own, then those of its findings."""
        nums = [i for i in as_list(q.get('issues'))]
        f = self.findings()
        for i in as_list(q.get('findings')):
            nums += as_list(f.get(i, {}).get('issue'))
        seen, out = set(), []
        for x in nums:
            if isinstance(x, int) and x not in seen:
                seen.add(x)
                out.append(x)
        return out


# ---------------------------------------------------------------- validation

def walk_text(obj):
    if isinstance(obj, dict):
        for v in obj.values():
            yield from walk_text(v)
    elif isinstance(obj, list):
        for v in obj:
            yield from walk_text(v)
    elif isinstance(obj, str):
        yield obj


# An asserted_note is a list of segments separated by ";". A segment "program (Case1, Case2)" or "program"
# is shown on that program's line of the "Asserted by" cell, its cases linked to their TEST_F lines;
# "program (other text)" adds the text to the program's line; any other segment is shown as text.
NOTE_SEGMENT = re.compile(r'^`?([\w.\-/]+)`?(?:\s*\((.*)\))?\.?$')
PROGRAM_LIKE = re.compile(r'^\d+\.\d|--')           # looks like a test program name (5.7.1--x, 7.11_y)
CASE_LIKE = re.compile(r'^(?:\w+\.)?[A-Z][A-Za-z0-9]*[a-z][A-Za-z0-9]*$')   # a CamelCase test case name


def validate(ch, errors, warnings):
    E = lambda m: errors.append('chapter %d: %s' % (ch.n, m))
    W = lambda m: warnings.append('chapter %d: %s' % (ch.n, m))
    R = ch.report
    if R is None:
        E('no report.yaml')
        return
    for k in ('chapter', 'title', 'lrm_pages', 'requirements'):
        if k not in R:
            E('report.yaml has no "%s"' % k)
    if R.get('chapter') != ch.n:
        E('report.yaml says chapter %r, its folder says %d' % (R.get('chapter'), ch.n))
    fids = ch.findings()
    for i, q in enumerate(R.get('requirements', []), 1):
        where = 'requirement %d (%s)' % (i, q.get('clause'))
        if not isinstance(q.get('clause'), str):
            E('%s: clause %r is not a string; quote it ("6.10" written bare reads as 6.1)' % (where, q.get('clause')))
            continue
        if not q.get('requirement'):
            E('%s has no "requirement"' % where)
        if q.get('status') not in STATUSES:
            E('%s: status %r is not one of %s' % (where, q.get('status'), ', '.join(STATUSES)))
        if bool(q.get('outside_clause')) == ch.inside(q['clause']):
            E('%s: outside_clause does not match its clause number' % where)
        entries = as_list(q.get('asserted_by'))
        if len(entries) > 5:
            E('%s lists %d programs (at most 5; use a glob such as "7.11_*")' % (where, len(entries)))
        for e in entries + [a.get('program') for a in as_list(q.get('against'))]:
            if e and not ch.expand(e):
                E('%s: "%s" is not a test program of %s' % (where, e, ch.folder.relative_to(REPO).as_posix()))
        for seg in re.split(r';\s*', (q.get('asserted_note') or '').strip()):
            m = NOTE_SEGMENT.match(seg.strip())
            if not m or not balanced(m.group(2) or ''):
                continue
            tests = ch.tests(m.group(1))
            if tests is None:
                if PROGRAM_LIKE.search(m.group(1)) and not ch.expand(m.group(1)):
                    W('%s: asserted_note names "%s", which is not a test program of %s'
                      % (where, m.group(1), ch.folder.relative_to(REPO).as_posix()))
                continue
            names = [c.strip().strip('`') for c in (m.group(2) or '').split(',') if c.strip()]
            if names and all(CASE_LIKE.match(c) for c in names):
                for c in names:
                    if c not in tests[1]:
                        W('%s: asserted_note names case "%s", which %s does not define' % (where, c, tests[0] or m.group(1)))
        for i_ in as_list(q.get('findings')):
            if i_ not in fids:
                E('%s cites %s, which is not in findings' % (where, i_))
        for x in as_list(q.get('issues')):
            if not isinstance(x, int):
                E('%s: issues must be davtests issue numbers' % where)
    for f in R.get('findings', []) or []:
        if f.get('issue') is not None and not isinstance(f['issue'], int):
            E('%s: issue must be the number of a davtests issue' % f.get('id'))
    # public content: nothing private may be published
    pats = private_patterns()
    for t in walk_text(R):
        for p in pats:
            m = p.search(t)
            if m:
                E('private reference "%s" in: %s' % (m.group(0), t.strip()[:80]))


def load_chapters(only=None):
    chs = []
    for d in sorted(CHAPTERS.glob('chapter-*'), key=lambda p: ckey(p.name)):
        if d.is_dir() and (not only or int(d.name.split('-')[1]) in only):
            chs.append(Chapter(d))
    return chs


def run_validate(chs, run):
    errors, warnings = [], []
    if not run.ok:
        errors.append('input/ has no regression run: run `covsite.py fetch` first')
    for ch in chs:
        validate(ch, errors, warnings)
    for w in warnings:
        print('WARNING', w)
    for e in errors:
        print('ERROR  ', e)
    print('%d chapter(s): %d error(s), %d warning(s)' % (len(chs), len(errors), len(warnings)))
    return not errors


# ---------------------------------------------------------------- rendering

# Front matter of a page that is one table: no table of contents beside it. The events and
# regression tables are also left out of the search index (thousands of rows).
TABLE_PAGE = '---\nhide:\n  - toc\n---\n'
TABLE_PAGE_NO_SEARCH = '---\nhide:\n  - toc\nsearch:\n  exclude: true\n---\n'

def build_info(run, up):
    """The block every page starts with: which builds the results come from."""
    env, meta = run.env, run.meta
    hlc_env = env.get('hlc', {})
    d, h, b = meta.get('davtests', {}), meta.get('hlc', {}), meta.get('hldb', {})

    def short(s):
        return esc(s[:10]) if s else ''

    def day(s):
        return esc(str(s)[:10]) if s else ''

    rows = [
        ('Last updated at<sup><a href="#build-note">*</a></sup>', esc(meta.get('generated', datetime.datetime.now(datetime.timezone.utc).strftime('%Y-%m-%d %H:%M UTC')))),
        ('Platform', esc(' '.join(x for x in (env.get('RUNNER_OS', ''), env.get('RUNNER_ARCH', '')) if x))),
        ('davtests', 'SHA <a href="https://github.com/%s/commit/%s"><code>%s</code></a>, %s' % (DAVTESTS, esc(run.sha), short(run.sha), day(d.get('date')))),
        ('HLC build used', 'Version %s, SHA <code>%s</code>, %s' % (esc(h.get('version', '')), short(h.get('sha') or hlc_env.get('sha', '')), day(h.get('date')))),
        ('HLDB build used', 'Version %s, SHA <code>%s</code>, %s' % (esc(b.get('version', '')), short(b.get('sha', '')), day(b.get('date')))),
    ]
    L = ['<div class="cov-build">', '<dl>']
    for k, v in rows:
        L.append('<dt>%s</dt><dd>%s</dd>' % (k, v))
    L.append('</dl>')
    L.append('<p id="build-note"><sup>*</sup> These pages are regenerated by hand from one regression run '
             '(<a href="https://github.com/%s/actions/runs/%s">run %s</a>); the tests and HLC may have '
             'changed since.</p>' % (DAVTESTS, esc(env.get('GITHUB_RUN_ID', '')), esc(env.get('GITHUB_RUN_NUMBER', '?'))))
    L.append('</div>')
    return '\n'.join(L) + '\n'


def chapter_totals(ch, run):
    t = collections.Counter()
    for test in run.chapter_tests(ch.n):
        c = run.counts(test)
        if c:
            t['T'] += c[0]
            t['P'] += c[1]
            t['F'] += c[2]
            t['S'] += c[3]
    return t


def render_index(chs, run):
    out = [TABLE_PAGE, '# %s\n' % SHARED['title'], SHARED['intro'].strip() + '\n', build_info(run, '')]
    rows = []
    tot = collections.Counter()
    for ch in chs:
        inside = ch.requirement_counts()
        t = chapter_totals(ch, run)
        partial = sum(inside[s] for s in PARTIAL)
        q = 'is:issue state:open label:"chapter-%d"' % ch.n
        url = 'https://github.com/%s/issues?q=%s' % (DAVTESTS, re.sub(r'\s', '+', q).replace('"', '%22'))
        ni = len(run.chapter_open_issues(ch.n))
        rows.append(['<a href="chapters/chapter-%d/">%d</a>' % (ch.n, ch.n), esc(ch.report['title']),
                     str(inside['Supported']), str(partial),
                     '<a href="%s">%s</a>' % (url, ni if run.have_issues else 'open'),
                     str(t['T']), str(t['P']), num(t['S'])])
        for k, v in (('sup', inside['Supported']), ('part', partial), ('iss', ni), ('T', t['T']), ('P', t['P']), ('S', t['S'])):
            tot[k] += v
    # No Fail column: a failing case never reaches master, so it would always be 0.
    total = ['', 'Total', str(tot['sup']), str(tot['part']), str(tot['iss']) if run.have_issues else '',
             str(tot['T']), str(tot['P']), str(tot['S'])]
    out.append(html_table('overview', ['Chapter', 'Title', 'Supported', 'Partially', 'Issues', 'Unit tests', 'Pass', 'Skipped'],
                          rows, bottom=total if len(rows) > 1 else None))
    out.append('**Supported** and **Partially** count the requirements of each clause: Partially is every '
               'requirement that is not fully supported (partially supported, not supported, not tested or '
               'unverified); informative text is not counted. **Issues** are the open davtests issues of the '
               'chapter. **Unit tests** are the gtest cases of the chapter\'s test programs '
               '(`hlc/Google/chapter-N`) in the regression run.\n')
    return '\n'.join(out)


MAX_CASES = 3


def balanced(text):
    depth = 0
    for c in text:
        depth += (c == '(') - (c == ')')
        if depth < 0:
            return False
    return depth == 0


def link_cases(h, cpp, lines, sha):
    """Links the test case names of one test file that appear in a piece of HTML (outside links)."""
    names = [c for c in lines if '.' not in c]
    if not cpp or not names:
        return h
    rx = re.compile(r'(?<![\w.])(%s)(?!\w)' % '|'.join(map(re.escape, sorted(names, key=len, reverse=True))))
    out, in_link = [], 0
    for part in re.split(r'(<[^>]+>)', h):
        if part.startswith('<'):
            if re.match(r'<a[\s>]', part):
                in_link += 1
            elif part == '</a>':
                in_link = max(0, in_link - 1)
            out.append(part)
        elif in_link:
            out.append(part)
        else:
            out.append(rx.sub(lambda m: repo_link('%s#L%d' % (cpp, lines[m.group(1)]), sha, m.group(1), tree=False), part))
    return ''.join(out)


def asserted_items(q, ch, sha):
    """The lines of a requirement's "Asserted by" cell: one per test program, with the cases the note names
    ("program (Case1, Case2, ...)"), then what is left of the note."""
    against = {a.get('program'): a for a in as_list(q.get('against'))}
    entries = as_list(q.get('asserted_by'))
    order = entries + [a for a in against if a not in entries]
    cases = collections.OrderedDict((e, []) for e in order)
    extras = collections.defaultdict(list)   # parenthetical text that is not a list of cases
    rest = []
    for seg in re.split(r';\s*', (q.get('asserted_note') or '').strip()):
        seg = seg.strip()
        if not seg:
            continue
        m = NOTE_SEGMENT.match(seg)
        tests = ch.tests(m.group(1)) if m and balanced(m.group(2) or '') else None
        if tests is None:
            rest.append(seg)
            continue
        lst = cases.setdefault(m.group(1), [])
        inner = (m.group(2) or '').strip()
        names = [c.strip().strip('`') for c in inner.split(',') if c.strip()]
        if '(' not in inner and all(c in tests[1] for c in names):
            lst.extend(c for c in names if c not in lst)
        elif inner and inner not in extras[m.group(1)]:
            extras[m.group(1)].append(inner)
    items = []
    for e, names in cases.items():
        tests = ch.tests(e)
        if tests is not None:
            cpp, lines = tests
            if cpp:
                s = repo_link(cpp, sha, e, tree=False)
            else:
                s = repo_link('hlc/Google/chapter-%d/%s' % (ch.n, ch.paths[e]), sha, e)
            if names:
                shown = [repo_link('%s#L%d' % (cpp, lines[c]), sha, c.split('.')[-1], tree=False) for c in names[:MAX_CASES]]
                more = ', &hellip;' if len(names) > MAX_CASES else ''
                s += ' <span title="%s">(%s%s)</span>' % (esc(', '.join(c.split('.')[-1] for c in names)), ', '.join(shown), more)
            for text in extras.get(e, []):
                s += ' (%s)' % link_cases(link_programs(inline(text), ch, sha), cpp, lines, sha)
        else:
            s = '<code>%s</code> (%d programs)' % (esc(e), len(ch.expand(e)))
        if e in against:
            s += ' <span class="nonstd" title="%s">(non standard)</span>' % esc(against[e].get('note', ''))
        items.append(s)
    items.extend(link_programs(inline(seg), ch, sha) for seg in rest)
    return items


def render_chapter(ch, run):
    R, n = ch.report, ch.n
    out = [TABLE_PAGE, '# Chapter %d: %s\n' % (n, R['title']), build_info(run, '../../')]
    reqs = sorted(R['requirements'], key=lambda q: bool(q.get('outside_clause')))
    rows = []
    counts = collections.Counter()
    asserted = 0
    all_issues = set()
    for q in reqs:
        items = asserted_items(q, ch, run.sha)
        nums = [x for x in ch.issues_of(q) if run.open_issue(x)]
        iss = '<ul>%s</ul>' % ''.join('<li>%s</li>' % run.issue_link(x) for x in nums) if nums else ''
        clause = esc(q['clause']) + ('<br><small>outside clause %d</small>' % n if q.get('outside_clause') else '')
        rows.append([clause, inline(q['requirement']), esc(q['status']), '<br>'.join(items), iss])
        if not q.get('outside_clause'):
            counts[q['status']] += 1
            asserted += bool(items)
            all_issues.update(nums)
    total_req = sum(counts.values())
    stat = '<br>'.join('%d %s' % (counts[s], s) for s in STATUSES if counts[s])
    totals = ['Total', '%d requirements' % total_req, stat, '%d asserted' % asserted,
              '%d open issues' % len(all_issues) if all_issues else '']
    out.append(html_table('reqs', ['Clause', 'Requirement', 'Status', 'Asserted by', 'Issues'], rows, top=totals, bottom=totals))
    notes = ['<b>Asserted by</b>: the test programs that assert the requirement, one per line, linked to their '
             'test file, with the test cases that assert it (at most three shown; hover for all); '
             '<i>(non standard)</i> marks one whose cases expect the opposite.',
             '<b>Issues</b>: the open davtests issues behind the row.']
    if any(q.get('outside_clause') for q in reqs):
        notes.append('Rows marked "outside clause %d" are rules of other clauses that a chapter %d test asserts; '
                     'they are not counted in the totals.' % (n, n))
    out.append('<div class="cov-notes">\n%s\n</div>\n' % '\n'.join('<p>%s</p>' % x for x in notes))
    return '\n'.join(out)


def render_events(run):
    out = [TABLE_PAGE_NO_SEARCH, '# Events index\n', build_info(run, '../'),
           'Every diagnostic (event) HLC and HLDB define, from the event tables of the HLC build used. '
           '**Tests** is the number of regression tests whose unit tests check that the event is reported.\n']
    users = collections.Counter()
    for t in run.unit:
        for e in run.asserted_events(t):
            users[e] += 1
    rows = []
    for e in run.events:
        pre = run.prefix.get(e.get('category'), '')
        msg = '<br>'.join(esc(m) for m in e.get('message', []))
        rows.append(['<span id="%s"></span><code>%s%04d</code>' % (anchor(e['name']), esc(pre), e['code']),
                     esc(e['name']), esc(e.get('category', '')), esc(e.get('severity', '')), msg, num(users[e['name']])])
    out.append(html_table('events', ['Code', 'Name', 'Category', 'Severity', 'Message', 'Tests'], rows))
    return '\n'.join(out)


def render_regression(run):
    out = [TABLE_PAGE_NO_SEARCH, '# Regression status\n', build_info(run, '../'),
           'Every test of the regression run, by the name the regression logs it under. **src** opens the '
           'SystemVerilog the test compiles, **test** its folder (command file, golden log and unit tests). '
           '**T**, **P**, **F**, **S**: unit tests (gtest cases), passed, failed, skipped. **Events** are '
           'the diagnostics its unit tests expect HLC to report.\n',
           '<input class="cov-filter" type="search" placeholder="Filter by name or event" data-table="regression">\n']
    rows = []
    tot = collections.Counter()
    for t in run.names:
        src, is_dir = source_of(t)
        links = []
        if src:
            links.append(repo_link(src, run.sha, 'src', tree=is_dir))
        if (REPO / 'hlc' / t).is_dir():
            links.append(repo_link('hlc/' + t, run.sha, 'test'))
        c = run.counts(t)
        T, P, F, S = c if c else ('', '', '', '')
        if c:
            tot['T'] += T
            tot['P'] += P
            tot['F'] += F
            tot['S'] += S
        ev = run.asserted_events(t)
        evs = '<ul>%s</ul>' % ''.join('<li><a href="../events/#%s">%s</a></li>' % (anchor(e), esc(e)) for e in ev) if ev else ''
        rows.append(['%s <small>(%s)</small>' % (esc(t), ', '.join(links)), str(T), str(P), str(F), str(S), evs])
    totals = ['%d tests' % len(run.names), str(tot['T']), str(tot['P']), str(tot['F']), str(tot['S']), '']
    out.append(html_table('regression', ['Name', 'T', 'P', 'F', 'S', 'Events'], rows, top=totals, attrs='id="regression"'))
    return '\n'.join(out)


def render_about():
    out = ['# About these pages\n', SHARED['method'].strip() + '\n', '## Statuses\n']
    out.append('\n'.join('- **%s**: %s' % (k, v) for k, v in SHARED['statuses'].items()) + '\n')
    return '\n'.join(out)


def write_sources(chs, run):
    docs = BUILD / 'docs'
    if BUILD.exists():
        shutil.rmtree(BUILD)
    (docs / 'chapters').mkdir(parents=True)
    shutil.copytree(ROOT / 'assets', docs / 'assets')
    (docs / 'index.md').write_text(render_index(chs, run), encoding='utf-8')
    (docs / 'events.md').write_text(render_events(run), encoding='utf-8')
    (docs / 'regression.md').write_text(render_regression(run), encoding='utf-8')
    (docs / 'about.md').write_text(render_about(), encoding='utf-8')
    nav = [{'Overview': 'index.md'}, {'Chapters': []}, {'Events index': 'events.md'},
           {'Regression status': 'regression.md'}, {'About': 'about.md'}]
    for ch in chs:
        f = 'chapters/chapter-%d.md' % ch.n
        (docs / f).write_text(render_chapter(ch, run), encoding='utf-8')
        nav[1]['Chapters'].append({'%d. %s' % (ch.n, ch.report['title']): f})
    cfg = {'INHERIT': '../mkdocs.yml', 'docs_dir': 'docs', 'site_dir': 'site', 'nav': nav}
    (BUILD / 'mkdocs.yml').write_text(yaml.safe_dump(cfg, sort_keys=False, allow_unicode=False), encoding='utf-8')
    print('wrote %s' % docs)


def mkdocs(*args):
    cmd = [sys.executable, '-m', 'mkdocs'] + list(args) + ['-f', str(BUILD / 'mkdocs.yml')]
    print(' '.join(cmd))
    return subprocess.call(cmd)


# ---------------------------------------------------------------- fetch

def unpack(src, dest):
    """Copy a downloaded artifact (a zip or a folder) into dest."""
    src = Path(src)
    if dest.exists():
        shutil.rmtree(dest)
    dest.mkdir(parents=True)
    if src.is_file() and zipfile.is_zipfile(src):
        with zipfile.ZipFile(src) as z:
            z.extractall(dest)
    elif src.is_dir():
        for p in src.iterdir():
            (shutil.copytree if p.is_dir() else shutil.copy2)(p, dest / p.name)
    else:
        sys.exit('%s is neither a zip nor a folder' % src)


def gh_file(repo, path, ref):
    out = gh('api', 'repos/%s/contents/%s?ref=%s' % (repo, path, ref), check=False)
    if not out:
        return None
    j = json.loads(out)
    if j.get('type') == 'submodule':
        return j
    return base64.b64decode(j.get('content', '')).decode('utf-8', errors='replace')


def commit_date(repo, sha):
    out = gh('api', 'repos/%s/commits/%s' % (repo, sha), '--jq', '.commit.committer.date', check=False)
    return out.strip() if out else ''


def cmake_version(text):
    m = re.search(r'project\s*\(\s*\w+\s+VERSION\s+([\d.]+)', text or '', re.I)
    return m.group(1) if m else ''


def fetch_meta():
    env = jload(INPUT / 'summary' / 'env.json', {})
    meta = {'generated': datetime.datetime.now(datetime.timezone.utc).strftime('%Y-%m-%d %H:%M UTC')}
    sha = env.get('GITHUB_SHA', '')
    meta['davtests'] = {'sha': sha, 'date': commit_date(DAVTESTS, sha) if sha else ''}
    hsha = env.get('hlc', {}).get('sha', '')
    h = {'sha': hsha}
    b = {}
    if hsha:
        h['date'] = commit_date('Apotell/hlc', hsha)
        h['version'] = cmake_version(gh_file('Apotell/hlc', 'CMakeLists.txt', hsha))
        sub = gh_file('Apotell/hlc', 'third_party/hldb', hsha)
        if isinstance(sub, dict) and sub.get('sha'):
            b['sha'] = sub['sha']
            b['date'] = commit_date('Apotell/hldb', sub['sha'])
            b['version'] = cmake_version(gh_file('Apotell/hldb', 'CMakeLists.txt', sub['sha']))
    meta['hlc'], meta['hldb'] = h, b
    jsave(INPUT / 'meta.json', meta)
    if not h.get('date') or not b.get('sha'):
        print('note: HLC/HLDB versions or dates not found (no read access?); the pages show what env.json records')


def fetch_issues():
    out = gh('issue', 'list', '-R', DAVTESTS, '--state', 'all', '--limit', '2000', '--json', 'number,title,state,labels')
    issues = json.loads(out)
    for i in issues:
        i['labels'] = [l['name'] for l in i.get('labels', [])]
    jsave(INPUT / 'issues.json', issues)
    print('issues.json: %d issues' % len(issues))


def fetch(a):
    if a.issues:
        fetch_issues()
        return
    if a.run_id:
        tmp = INPUT / 'download'
        if tmp.exists():
            shutil.rmtree(tmp)
        gh('run', 'download', str(a.run_id), '-R', DAVTESTS, '-p', 'Summary_*', '-p', 'cpp_tests_*', '-D', str(tmp))
        summ = sorted(tmp.glob('Summary_*'))
        if not summ:
            sys.exit('run %s has no Summary artifact' % a.run_id)
        unpack(summ[0], INPUT / 'summary')
        cpp = INPUT / 'cpp_tests'
        if cpp.exists():
            shutil.rmtree(cpp)
        cpp.mkdir(parents=True)
        for d in tmp.glob('cpp_tests_*'):
            shutil.copytree(d, cpp / d.name)
        shutil.rmtree(tmp)
    else:
        if not a.summary:
            sys.exit('fetch needs --run-id, or --summary (and --cpp-tests), or --issues')
        unpack(a.summary, INPUT / 'summary')
        cpp = INPUT / 'cpp_tests'
        if cpp.exists():
            shutil.rmtree(cpp)
        cpp.mkdir(parents=True)
        if a.cpp_tests:
            for log in Path(a.cpp_tests).rglob('LastTest.log'):
                shutil.copytree(log.parent, cpp / log.parent.name)
    fetch_meta()
    fetch_issues()
    print('input/ holds run %s' % jload(INPUT / 'summary' / 'env.json', {}).get('GITHUB_RUN_NUMBER', '?'))


# ---------------------------------------------------------------- main

SHARED = {}


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest='cmd', required=True)
    p = sp.add_parser('fetch')
    p.add_argument('--run-id', help='database id of a hlc workflow run of davtests (the number in its URL)')
    p.add_argument('--summary', help='a Summary_* artifact already downloaded (zip or folder)')
    p.add_argument('--cpp-tests', help='a folder holding the cpp_tests_* artifacts (their LastTest.log)')
    p.add_argument('--issues', action='store_true', help='refresh only input/issues.json')
    p = sp.add_parser('validate')
    p.add_argument('-c', '--chapter', type=int, nargs='*')
    sp.add_parser('build')
    sp.add_parser('serve')
    p = sp.add_parser('publish')
    p.add_argument('--push', action='store_true', help='push gh-pages to origin (default: commit it locally only)')
    a = ap.parse_args()
    SHARED.update(yload(ROOT / 'shared.yaml'))
    if a.cmd == 'fetch':
        return fetch(a)

    run = Run()
    chs = load_chapters(getattr(a, 'chapter', None))
    if not run_validate(chs, run):
        sys.exit(1)
    if a.cmd == 'validate':
        return
    chs = [ch for ch in chs if ch.report is not None]
    write_sources(chs, run)
    if mkdocs('build', '--strict') != 0:
        sys.exit(1)
    if a.cmd == 'serve':
        sys.exit(mkdocs('serve'))
    if a.cmd == 'publish':
        from ghp_import import ghp_import
        msg = 'Publish the coverage pages of regression run %s' % run.env.get('GITHUB_RUN_NUMBER', '?')
        ghp_import(str(BUILD / 'site'), mesg=msg, branch='gh-pages', push=a.push, remote='origin', nojekyll=True)
        print('gh-pages: committed%s: %s' % (' and pushed' if a.push else ' locally (push with `git push origin gh-pages`)', msg))


if __name__ == '__main__':
    main()
