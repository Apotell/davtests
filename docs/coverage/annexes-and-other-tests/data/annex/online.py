"""For items used only by tests that report errors: is any error on a line that uses the item?

For each item, the tests that use it are read again from their original sources (comments and strings blanked, line
numbers kept) and the lines with the item are compared with the lines of HLC's fatal, syntax and error messages.
"""
import json, re, sys, collections
from pathlib import Path
HERE = Path(__file__).resolve().parent
V2, REPO = HERE.parent, HERE.parents[3]
sys.path.insert(0, str(V2 / 'rest'))
import glob
I = json.load(open(HERE / 'items.json'))
parts = {}
for f in HERE.glob('items.[0-9]*.json'):
    parts.update(json.load(open(f)))
L = {}
for f in glob.glob(str(V2 / 'data/logs.*.json')):
    L.update(json.load(open(f)))
CMT = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"', re.S)


def blank(t):
    return CMT.sub(lambda m: re.sub(r'[^\n]', ' ', m.group(0)), t)


def srcs(t):
    d = REPO / 'hlc' / t
    cmd = ' '.join(re.sub(r'^\s*#.*$', '', p.read_text(encoding='utf-8', errors='replace'), flags=re.M) for p in d.glob('*.hlc')).split()
    wd, out, inc = d, [], []
    for i, a in enumerate(cmd):
        if a == '-wd':
            wd = Path(str(cmd[i + 1]).replace('${HLC_DIR}', str(REPO)))
            wd = wd if wd.is_absolute() else d / wd
        elif a.startswith('+incdir+'):
            inc += [wd / x for x in a.split('+')[2:] if x]
        elif a.startswith('-I') and len(a) > 2:
            inc.append(wd / a[2:])
        elif re.search(r'\.(sv|v|svh|vh|map|cfg|sva|svr|pkg|inc)$', a) and not a.startswith(('+', '-')) and (wd / a).is_file():
            out.append(wd / a)
    seen, q = set(), list(out)
    while q:
        f = q.pop()
        if f in seen or not f.is_file():
            continue
        seen.add(f)
        for n in re.findall(r'`include\s+"([^"]+)"|^\s*include\s+([^\s;"]+)\s*;', f.read_text(encoding='utf-8', errors='replace'), re.M):
            n = n[0] or n[1]
            for b in [f.parent, wd] + inc:
                if (b / n).is_file():
                    q.append(b / n)
    return seen


def uses(t, rx):
    r = {}
    for f in srcs(t):
        s = blank(f.read_text(encoding='utf-8', errors='replace'))
        ls = [i + 1 for i, l in enumerate(s.split('\n')) if re.search(rx, l)]
        if ls:
            r[f.name] = ls
    return r


def report(name, tests, rx):
    ok = []
    for t in tests:
        u = uses(t, rx)
        if not u:
            continue
        bad = [m for m in L[t]['msgs'] if m[0] in ('FTL', 'SNT', 'ERR')]
        on = [m for m in bad if m[2] in u and m[3] in u[m[2]]]
        snt = [m for m in bad if m[0] == 'SNT' and m[2] in u]
        ok.append((len(on), len(snt), len(bad), t, u, on))
    ok.sort(key=lambda x: x[:3])
    print('\n##', name, '|', len(tests), 'tests |', len([1 for x in ok if not x[0] and not x[1]]), 'with no message on the line and no syntax error in the file')
    for o in ok[:4]:
        print('   on line %d, syntax errors in file %d, errors %d: %s %s %s' % (o[0], o[1], o[2], o[3], {k: v[:6] for k, v in o[4].items()}, [m[:5] for m in o[5][:2]]))
    return ok


if __name__ == '__main__' and len(sys.argv) > 1:
    for m in sys.argv[1:]:
        ts = [t for t in parts if ['process', m] in [list(g) for g in parts[t]['G']]]
        ts = sorted(ts, key=lambda t: sum(L[t]['count'].values()))[:7]
        report('process ' + m, ts, r'\.\s*%s\b' % m)
    sys.exit()
if __name__ == '__main__':
    small = lambda ts: sorted(ts, key=lambda t: (sum(L[t]['count'].values())))[:14]
    for k in [k for k, r in I['B'].items() if r['tests'] and not r['clean']]:
        report(k, small([t for t in parts if k in parts[t]['kw']]), r'(?<![\w$.`])%s(?![\w$])' % k)
    for k in [k for k, r in I['G'].items() if r['tests'] and not r['clean']]:
        c, m = k.split()
        report(k, small([t for t in parts if [c, m] in [list(g) for g in parts[t]['G']]]), r'\.\s*%s\b' % m)
