"""Which files under tests/ and third_party/UVM HLC reads when all tests run.

HLC's log names every compiled file ("[INF:PP1200] Preprocessing source file") and, with the syntax tree (-d ast), each file
with the files it includes ("FILE<0>:", "INCL<n>:"). A name starts with $SourceNN, the folder of the NN-th -wd option.
For the tests whose tree log was not kept (extra_scan.py), the includes are followed in the sources: in the folder of the
including file, then in the +incdir+ and -I folders of the command, then by a name that occurs once in the same project.
Lists for -f, library maps and archives that a command names count as read too. A test that is never run reads nothing.
"""
import collections, functools, gzip, json, re, subprocess
from pathlib import Path
HERE = Path(__file__).resolve().parent
V2, REPO = HERE.parent, HERE.parents[3]
files = subprocess.run(['git', '-C', str(REPO), '-c', 'core.quotepath=off', 'ls-files', 'tests', 'third_party/UVM'],
                       capture_output=True, text=True, encoding='utf-8').stdout.splitlines()
low = {f.lower(): f for f in files}
base = collections.defaultdict(list)
for f in files:
    base[f.rsplit('/', 1)[-1].lower()].append(f)
tests = [l.strip() for l in open(V2 / 'tests_new.txt', encoding='utf-8') if l.strip()]
ran = {r['test'] for r in json.load(open(HERE / 'rows.json', encoding='utf-8')) if r['result'] != 'not run'}
READ = re.compile(rb'^(?:\[INF:(PP1200)\] Preprocessing source file "|(FILE|INCL)<\d+>: ?)\$Source(\d+)/([^"\r\n]*)', re.M)
INC = re.compile(r'^\s*`include\s+["<]([^">\n]+)[">]', re.M)
SV = ('.sv', '.v', '.svh', '.vh', '.sva', '.svi', '.pkg', '.vg', '.vp', '.svp', '.inc', '.vinc', '.verilog', '.sv.gz')
used, missing, guess = {}, [], collections.Counter()


def norm(p):
    parts = []
    for x in p.replace('\\', '/').split('/'):
        if x == '..':
            parts and parts.pop()
        elif x not in ('', '.'):
            parts.append(x)
    return '/'.join(parts)


@functools.lru_cache(None)
def includes(f):
    return tuple(dict.fromkeys(INC.findall((REPO / f).read_text(encoding='utf-8', errors='replace'))))


def words(p):
    t = re.sub(r'^\s*(#|//).*$', '', p.read_text(encoding='utf-8', errors='replace'), flags=re.M)
    return t.replace('${HLC_DIR}', '$ROOT').split()


def rel(p, wd):
    return norm(p[len('$ROOT'):]) if p.startswith('$ROOT') else norm(wd + '/' + p)


def incdirs(args, wd, depth=0):
    """Include folders of a command, also those in its -f lists; every list and map file it names is marked as read.

    A path is relative to the -wd folder before it.
    """
    out, home = [], wd
    for i, a in enumerate(args):
        if a == '-wd' and i + 1 < len(args):
            wd = rel(args[i + 1], home)
        elif a.startswith('+incdir+'):
            out += [rel(x, wd) for x in a[8:].split('+') if x]
        elif a.startswith('-I') and len(a) > 2:
            out.append(rel(a[2:], wd))
        elif not a.startswith(('+', '-')):
            f = low.get(rel(a, wd).lower())
            if f:
                if not f.lower().endswith(SV):          # a source counts only when HLC says that it compiles it
                    used.setdefault(f, 'named')
                if i and args[i - 1] in ('-f', '-F') and depth < 5:
                    out += incdirs(words(REPO / f), wd, depth + 1)
    return out


for t in tests:
    if t not in ran:
        continue
    d, name = REPO / 'hlc' / t, t.replace('/', '__')
    args, wds = [x for p in d.glob('*.hlc') for x in words(p)], ['hlc/' + t]
    wds += [rel(args[i + 1], 'hlc/' + t) for i, a in enumerate(args[:-1]) if a == '-wd']
    dirs = incdirs(args, wds[0])
    data = (d / (t.rsplit('/', 1)[-1] + '.log')).read_bytes()
    extra = V2 / 'data/trees' / (name + '.log.gz')
    hits = READ.findall(data)
    trees = lambda: {h[2:] for h in hits if h[0]} <= {h[2:] for h in hits if h[1] == b'FILE'}      # a tree for each compiled file
    exact = trees()
    if not exact and extra.exists() and not extra.with_name(name + '.scan.json.gz').exists():
        hits += READ.findall(gzip.open(extra).read())
        exact = trees()
    if exact:
        guess['tests with a tree for each file'] += 1
    mine = []
    for pp, kind, n, p in hits:
        n = int(n)
        p = p.decode('utf-8', 'replace')
        f = low.get(norm(wds[n] + '/' + p).lower()) if n < len(wds) else None
        if not f:                                       # a folder that HLC adds itself: look below the folders of the command
            same = [x for x in base[p.rsplit('/', 1)[-1].lower()] if x.lower().endswith('/' + p.lower()) and any(x.startswith(q + '/') for q in wds[1:])]
            f = same[0] if len(same) == 1 else None
        if f:
            used[f] = 'compiled' if kind != b'INCL' and used.get(f) != 'included' else used.get(f) or 'included'
            mine.append(f)
        elif pp:
            missing.append((t, wds[n] if n < len(wds) else n, p))
    if exact:
        continue
    todo, seen = list(dict.fromkeys(mine)), set(mine)
    while todo:
        f = todo.pop()
        for n in includes(f):
            c = next((low[x.lower()] for x in [norm(q + '/' + n) for q in [f.rsplit('/', 1)[0], *dirs, *wds[1:]]] if x.lower() in low), None)
            if not c:
                top = '/'.join(f.split('/')[:3 if f.startswith('third_party') else 2]) + '/'
                same = [x for x in base[n.replace('\\', '/').rsplit('/', 1)[-1].lower()] if x.startswith(top) and x.lower().endswith('/' + norm(n).lower())]
                c = same[0] if len(same) == 1 else None
                guess['by a name that occurs once' if c else 'not found'] += 1
            if c and c not in seen:
                seen.add(c)
                todo.append(c)
                used.setdefault(c, 'included')
    guess['tests whose includes were followed'] += 1
tops = collections.defaultdict(collections.Counter)
for f in files:
    p = f.split('/')
    top = '/'.join(p[:3] if f.startswith('third_party') else p[:2])
    sv = f.lower().endswith(SV)
    tops[top].update({'files': 1, 'sv': sv, 'used': f in used, 'sv_used': sv and f in used})
json.dump({'used': used, 'tops': tops, 'missing': missing[:200], 'unused_sv': [f for f in files if f not in used and f.lower().endswith(SV)]},
          open(HERE / 'files.json', 'w'), indent=0)
if __name__ == '__main__':
    print(len(files), 'files;', sum(t['sv'] for t in tops.values()), 'SystemVerilog,', sum(t['sv_used'] for t in tops.values()), 'read by a test;', dict(collections.Counter(used.values())), dict(guess))
    print('compiled but not in the repository:', len(missing), missing[:5])
    print('folders with no file read:', [(k, dict(v)) for k, v in tops.items() if not v['used']])
    print('headers with another ending that tests read:', sum(1 for f in used if f.lower().endswith('.h')), [f for f in used if f.lower().endswith('.h')][:20])
