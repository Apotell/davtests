"""Annex G: for each std package method, the tests that call it and whether HLC gives a message on a line with the call.

A call counts as accepted when no fatal, syntax, error or "Cannot resolve" message is on a line that holds it. Uses the
calls items.py found (variables declared with the class) and online.py's line search. Writes methods.json.
"""
import json, re, sys
WHICH = sys.argv[1:]
sys.argv = ['x']
exec(open('online.py', encoding='utf-8').read().split("if __name__ == '__main__' and")[0])
from functools import lru_cache
srcs = lru_cache(None)(srcs)


@lru_cache(None)
def lines_of(f):
    return blank(f.read_text(encoding='utf-8', errors='replace')).split('\n')


def uses(t, rx):
    r, c = {}, re.compile(rx)
    for f in srcs(t):
        ls = [i for i, l in enumerate(lines_of(f), 1) if c.search(l)]
        if ls:
            r[f.name] = ls
    return r


gt = json.load(open(V2 / 'gtest/gtest.json'))
cpp = {}
for r in gt.values():
    a = cpp.setdefault(r['test'], [0, 0, 0])
    a[0] += r['PASS']; a[1] += r['SKIP']; a[2] += r['FAIL']
CLS = {'semaphore': 'new put get try_get', 'mailbox': 'new num put try_put get try_get peek try_peek',
       'process': 'self status kill await suspend resume srandom get_randstate set_randstate', 'weak_reference': 'new get clear get_id',
       'randomize': 'std::randomize'}
out = {}
for c, ms in CLS.items():
    for m in ms.split():
        if WHICH and c not in WHICH:
            continue
        ts = [t for t in parts if [c, m] in [list(g) for g in parts[t]['G']]]
        prog = sorted((t for t in ts if t in cpp), key=lambda t: (not t.startswith(('Google/chapter', 'ErrorCatalog')), sum(L[t]['count'].values())))[:8]
        gold = sorted((t for t in ts if t not in cpp), key=lambda t: sum(L[t]['count'].values()))[:6]
        rx = r'\bstd\s*::\s*randomize\b' if c == 'randomize' else r'\bnew\b' if m == 'new' else r'(?:\.|::)\s*%s\b' % m
        rows = []
        for t in prog + gold:
            u = uses(t, rx)
            if c != 'randomize' and m == 'new':        # only the lines that also name the class, or a variable of it
                keep = {}
                for f in srcs(t):
                    s = '\n'.join(lines_of(f))
                    if c not in s:
                        continue
                    vs = {v for a in re.findall(r'\b%s\b\s*(?:#\s*\([^)]*\))?\s+([^;(){}]*)' % c, s) for v in re.findall(r'[A-Za-z_]\w*', a)} - {'new'}
                    for i, l in enumerate(s.split('\n'), 1):
                        if re.search(r'\bnew\b', l) and (re.search(r'\b%s\b' % c, l) or (re.search(r'([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*=\s*new\b', l) or [0, ''])[1] in vs):
                            keep.setdefault(f.name, []).append(i)
                u = keep
            bad = [x for x in L[t]['msgs'] if (x[0] in ('FTL', 'SNT', 'ERR') or (x[1] == 'DV4830')) and x[2] in u and x[3] in u[x[2]]]
            cmd = ' '.join(p.read_text(encoding='utf-8', errors='replace') for p in (REPO / 'hlc' / t).glob('*.hlc'))
            rows.append({'test': t, 'cpp': cpp.get(t), 'lines': {k: v[:5] for k, v in u.items()}, 'on_line': bad[:3],
                         'nobuiltin': '-nobuiltin' in cmd, 'errors': sum(n for k, n in L[t]['count'].items() if k[:3] in ('FTL', 'SNT', 'ERR'))})
        out[c + ' ' + m] = {'tests': len(ts), 'rows': rows}
        fine = [r for r in rows if r['lines'] and not r['on_line']]
        print('%-24s tests %3d | C++ accepted: %s | C++ with a message: %s | golden accepted: %s' % (c + ' ' + m, len(ts),
              [r['test'].split('/')[-1] for r in fine if r['cpp']], [(r['test'].split('/')[-1], r['on_line'][0][:2] if r['on_line'] else 'no line') for r in rows if r['cpp'] and r not in fine],
              [r['test'].split('/')[-1] for r in fine if not r['cpp']][:4]))
json.dump(out, open('methods.%s.json' % ('_'.join(WHICH) or 'all'), 'w'), indent=1)
