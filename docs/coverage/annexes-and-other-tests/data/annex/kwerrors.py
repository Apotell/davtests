"""Annex B: the keywords that only tests with errors use. For each, a test whose errors are not on a line with the keyword.

Writes kwerrors.json: keyword -> test, its error counts, the lines with the keyword, and any message on them.
"""
import json, re, sys
sys.argv = ['x']
exec(open('online.py', encoding='utf-8').read().split("if __name__ == '__main__' and")[0])
gt = json.load(open(V2 / 'gtest/gtest.json'))
cpp = {}
for r in gt.values():
    cpp.setdefault(r['test'], []).append([r['PASS'], r['SKIP'], r['FAIL']])
out = {}
for k, r in I['B'].items():
    if not r['tests'] or r['clean']:
        continue
    cand = []
    for t in [t for t in parts if k in parts[t]['kw']]:
        u = uses(t, r'(?<![\w$.`])%s(?![\w$])' % k)
        bad = [m for m in L[t]['msgs'] if m[0] in ('FTL', 'SNT', 'ERR')]
        on = [m for m in bad if m[2] in u and m[3] in u[m[2]]]
        cand.append({'test': t, 'cpp': cpp.get(t), 'errors': sum(n for c, n in L[t]['count'].items() if c[:3] in ('FTL', 'ERR')),
                     'syntax': sum(n for c, n in L[t]['count'].items() if c[:3] == 'SNT'), 'lines': {f: v[:8] for f, v in u.items()}, 'on_line': on[:3]})
    cand.sort(key=lambda c: (not c['lines'], len(c['on_line']), not c['cpp'], c['errors']))
    out[k] = cand
    c = cand[0]
    print(k, '|', c['test'], 'C++' if c['cpp'] else 'golden', '| errors', c['errors'], 'syntax', c['syntax'], '| lines', c['lines'], '| on line', c['on_line'][:1], '| other tests', [(x['test'], len(x['on_line']), bool(x['lines'])) for x in cand[1:]])
json.dump(out, open('kwerrors.json', 'w'), indent=1)
