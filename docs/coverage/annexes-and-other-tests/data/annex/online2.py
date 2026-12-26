"""Keywords that no error-free C++ program uses: do C++ programs with errors use them on lines without an error?"""
import json, re, sys
sys.argv = ['x']
exec(open('online.py', encoding='utf-8').read().split("if __name__ == '__main__' and")[0])
G = json.load(open(V2 / 'gtest/gtest.json'))
cpp = {r['test'] for r in G.values()}
res = {}
for k, r in I['B'].items():
    if r['cpp_clean'] or not r['tests']:
        continue
    ts = sorted([t for t in parts if t in cpp and k in parts[t]['kw']], key=lambda t: sum(L[t]['count'].values()))[:8]
    good = []
    for t in ts:
        u = uses(t, r'(?<![\w$.`])%s(?![\w$])' % k)
        bad = [m for m in L[t]['msgs'] if m[0] in ('FTL', 'SNT', 'ERR')]
        if u and not any(m[2] in u and (m[3] in u[m[2]] or m[0] == 'SNT') for m in bad):
            good.append(t)
    res[k] = [good[:2], ts[:3]]
    print(k, '| C++ programs with it:', len(ts), '| fine:', good[:2], '| others:', [t for t in ts if t not in good][:3])
json.dump(res, open('online2.json', 'w'), indent=0)
