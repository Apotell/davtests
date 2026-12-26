"""Copy the two reports and the data behind them into the repository, ready for a commit.

Usage: python publish.py <target folder in the repository>
- Text files are copied with the paths of this PC replaced: <davtests> is the checkout, <home> the user folder.
- Raw run logs go into zip files, with the same replacement and without the table of HLC's own run times.
- Left out: text of the standard (productions.json, raw_*.txt), HLC databases, build output, the syntax tree logs.
Every text written is checked against docs/coverage/tools/private_terms.txt.
"""
import gzip, re, shutil, sys, zipfile
from pathlib import Path

V = Path(__file__).resolve().parent
REPO = V.parents[2]
T = (REPO / sys.argv[1]).resolve()
assert T.is_relative_to(REPO / 'docs/coverage') and T.name == 'annexes-and-other-tests', T
D = T / 'data'
terms = [l.rstrip('\n') for l in open(REPO / 'docs/coverage/tools/private_terms.txt', encoding='utf-8') if l.strip() and not l.startswith('#')]
terms += ['(?i)' + 'sure' + 'log', '(?i)' + 'uh' + 'dm']      # names that davtests no longer uses
# each private term with the longest plain text in it: the slow regex runs only on a file that holds this text
TERMS = [(max(re.findall(r'[A-Za-z_]{3,}', re.sub(r'\\[a-z]|\[[^\]]*\]|\([^)]*\)', ' ', p)) or [''], key=len), re.compile(p, re.M)) for p in terms]


def anyform(path):
    """A regex for a path of this PC, with / or \\ (doubled in JSON) or as Git Bash writes it (/d/...)."""
    drive, *parts = Path(path).as_posix().split('/')
    tail = r'(?:/|\\{1,2})'.join(re.escape(x) for x in parts)
    return re.compile(r'(?i)(?:\b%s(?:/|\\{1,2})|(?<![\w.])/%s/)%s' % (re.escape(drive), drive[0], tail))


TOOLS = REPO.parent
PATHS = [(anyform(REPO), '<davtests>'), (anyform(Path.home()), '<home>'), (anyform(TOOLS / 'ninja-win/ninja.exe'), '<ninja>'), (anyform(TOOLS / 'docs'), '<docs>'),
         (re.compile(r'(?i)"?c[:]/Program Files/Microsoft Visual Studio/[^"]*?/bin/cmake\.exe"?'), '<cmake>'), (re.compile(r'(?i)\bc[:]/Program Files/LLVM/bin'), '<llvm>/bin')]
TIMING = re.compile(r'(?m)^[-+ ]? *[A-Z][^\n]*? +\d+ ms +\d+ call\(s\) +\d+ ms/call\r?\n')      # rows of the table of HLC's own run times
hits, count, size = {}, 0, 0


def clean(t, name):
    if re.search('potelle|Users|Program Files', t, re.I):
        for rx, to in PATHS:
            t = rx.sub(lambda m: to, t)
    if ' call(s) ' in t:
        t = TIMING.sub('', t)
    low = t.lower()
    for text, rx in TERMS:
        for m in rx.finditer(t) if text.lower() in low else ():
            # "Reachability" is the name of a public test family, "%t:\\" a format string in a test
            if m.group(0) != 'Reachability' and t[max(0, m.start() - 1):m.end()] != '%t:\\':
                hits.setdefault(name, []).append(t[max(0, m.start() - 40):m.end() + 40].replace('\n', ' '))
    assert Path.home().name.lower() not in t.lower(), name
    return t


def read(p):
    b = gzip.open(p, 'rb').read() if p.suffix == '.gz' else p.read_bytes()
    return b.decode('utf-8', errors='surrogateescape').replace('\r\n', '\n')


def put(src, rel, binary=False):
    global count, size
    to = T / rel
    to.parent.mkdir(parents=True, exist_ok=True)
    data = src.read_bytes() if binary else clean(read(src), rel).encode('utf-8', errors='surrogateescape')
    to.write_bytes(data)
    count, size = count + 1, size + len(data)


def tree(folder, patterns, drop=()):
    for pat in patterns:
        for p in sorted((V / folder).glob(pat)):
            if p.is_file() and not any(re.fullmatch(x, p.name) for x in drop):
                put(p, 'data/%s' % p.relative_to(V).as_posix())


def pack(folder, patterns, to):
    """The logs never change after a run, so the zip file is kept in pack/ and made again only when a log is newer."""
    global count, size
    f, kept = D / to, V / 'pack' / to
    files = sorted(p for pat in patterns for p in (V / folder).glob(pat))
    if not kept.exists() or kept.stat().st_mtime < max(p.stat().st_mtime for p in files):
        kept.parent.mkdir(parents=True, exist_ok=True)
        with zipfile.ZipFile(kept.with_suffix('.tmp'), 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
            for p in files:
                name = p.name[:-3] if p.suffix == '.gz' else p.name
                i = zipfile.ZipInfo(name, date_time=(2026, 12, 26, 0, 0, 0))
                i.compress_type = zipfile.ZIP_DEFLATED
                z.writestr(i, clean(read(p), '%s!%s' % (to, name)).encode('utf-8', errors='surrogateescape'))
        if any(k.startswith(to + '!') for k in hits):               # not kept, so that the next run checks it again
            kept = kept.with_suffix('.tmp')
        else:
            kept.with_suffix('.tmp').replace(kept)
    f.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(kept, f)
    count, size = count + 1, size + f.stat().st_size


if T.exists():
    shutil.rmtree(T)
for src, to in (('report/annexes.md', 'annexes.md'), ('report/other-tests.md', 'other-tests.md'), ('rest/tests-outside-reports.csv', 'tests-outside-reports.csv'),
                ('report/README.md', 'README.md')):
    put(V / src, to)
for pdf in ('Annexes A to Q Coverage report.pdf', 'Tests outside the coverage reports.pdf'):
    if (V / 'report' / pdf).exists():
        put(V / 'report' / pdf, pdf, binary=True)
tree('.', ['scan_logs.py', 'treescan.py', 'extra_trees.py', 'extra_scan.py', 'publish.py', 'tests_new.txt', 'tests_old.txt', 'cpp_new.txt', 'cpp_old.txt'])
tree('state', ['*.json'])
tree('report', ['*.py', 'run_info.json'])
tree('data', ['logs.*.json'])
tree('annex', ['*.py', '*.json', '*.out'], drop=(r'productions\.json', r'items\.\d\.json'))
tree('golden', ['*.py', '*.sh', 'final.json', 'results/*', 'diffs/*'])
pack('golden', ['newlogs/*.gz'], 'golden/new-logs.zip')
tree('gtest', ['*.py', 'gtest.json'])
pack('gtest', ['run/*.log', 'run/*.xml', 'run/*.exit'], 'gtest/run-logs.zip')
tree('rest', ['*.py', '*.json', '*.out', 'gaps/*', 'purpose/*', 'event/summary.md', 'event/event_coverage.json', 'event/excluded.json'], drop=(r'skips\.json', r'msg_examples\.json'))
tree('unskip', ['*.py', '*.sh', 'filter.txt', 'results.json', 'byhand.json', 'disable.out'])
pack('unskip', ['run/*.log', 'run/*.xml', 'run/*.exit'], 'unskip/run-logs.zip')
tree('repro', ['*/*.py', '*/*.sv', '*/*.hlc', '*/*.txt', '*/*.md'], drop=(r'out\.txt',))
print(count, 'files', round(size / 1e6, 1), 'MB')
for k, v in list(hits.items())[:30]:
    print('PRIVATE', k, len(v), v[:2])
sys.exit(1 if hits else 0)
