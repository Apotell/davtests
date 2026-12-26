"""Tests that compile exactly the same source text (by the hash of their compiled files, in any order)."""
import collections, hashlib, json, re, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
REPO = HERE.parents[3]
sys.argv = ['files.py']
PRE = re.compile(rb'^\[INF:PP1200\] Preprocessing source file "\$Source(\d+)/([^"\r\n]*)"', re.M)
tests = [l.strip() for l in open(HERE.parent / 'tests_new.txt', encoding='utf-8') if l.strip()]
H = {}


def h(p):
    if p not in H:
        H[p] = hashlib.md5(p.read_bytes().replace(b'\r\n', b'\n').strip()).hexdigest() if p.is_file() else None
    return H[p]


def norm(p):
    out = []
    for x in p.replace('\\', '/').split('/'):
        out.pop() if x == '..' and out else out.append(x) if x not in ('', '.', '..') else None
    return '/'.join(out)


groups, same = collections.defaultdict(list), collections.defaultdict(list)
DROP = ('-writepp', '-nobuiltin')
for t in tests:
    d = REPO / 'hlc' / t
    cmd = ' '.join(l for p in d.glob('*.hlc') for l in p.read_text(encoding='utf-8', errors='replace').splitlines() if not l.lstrip().startswith('#')).split()
    wds = ['hlc/' + t] + [norm('hlc/' + t + '/' + cmd[i + 1]) if not cmd[i + 1].startswith('$') else norm(cmd[i + 1].replace('${HLC_DIR}/', ''))
                          for i, a in enumerate(cmd[:-1]) if a == '-wd']
    log = d / (t.rsplit('/', 1)[-1] + '.log')
    if not log.exists():
        continue
    with open(log, 'rb') as f:
        s = [(int(n), p.decode('utf-8', 'replace')) for n, p in PRE.findall(f.read(3_000_000)) if int(n) < len(wds)]
    hs = sorted(x for x in {h(REPO / wds[n] / p) for n, p in s} if x)
    if hs:
        groups[tuple(hs)].append(t)
        o, i = [], 0
        while i < len(cmd):
            a = cmd[i]
            if a in ('-wd', '-mt'):
                i += 2
                continue
            if not (a in DROP or re.search(r'\.(sv|v|svh|vh)$', a) and not a.startswith(('+', '-'))):
                o.append(a)
            i += 1
        same[(tuple(hs), ' '.join(o))].append(t)
d = sorted((g for g in groups.values() if len(g) > 1), key=len, reverse=True)
pair = collections.Counter()
for g in d:
    pair[tuple(sorted({t.split('/')[0] + ('/' + t.split('/')[1] if t.startswith('Google') else '') for t in g}))] += 1
e = sorted((g for g in same.values() if len(g) > 1), key=len, reverse=True)
fam = collections.Counter(tuple(sorted({t.split('/')[0] for t in g})) for g in e)
print('same files and same options:', len(e), 'groups,', sum(map(len, e)), 'tests,', sum(len(g) - 1 for g in e), 'more than one each;', fam.most_common(12))
json.dump({'groups': d, 'exact': e}, open(HERE / 'dupes.json', 'w'), indent=0)
print(len(d), 'groups of tests with the same compiled files,', sum(map(len, d)), 'tests,', sum(len(g) - 1 for g in d), 'more than needed for one each')
for k, v in pair.most_common(25):
    print(v, k)
print([g for g in d if len(g) > 5][:4])
