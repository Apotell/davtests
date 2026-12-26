"""Everything the report on the tests outside the chapter reports counts: rest.json and tests-outside-reports.csv.

A test is a .hlc command file (tests_new.txt). It is outside the chapter reports when it is not a C++ program under
hlc/Google/chapter-N. Inputs: golden/final.json (new logs against stored logs), gtest/gtest.json (C++ programs),
data/logs.*.json (messages), rest/purpose/*.json (one line per test written for HLC), rest/dupes.json.
"""
import collections, csv, glob, json, re
from pathlib import Path
HERE = Path(__file__).resolve().parent
V2, REPO = HERE.parent, HERE.parents[3]
C = collections.Counter
SUITES = ['Verilator', 'Icarus', 'YosysTests', 'UtdSV', 'YosysTestSuite', 'Yosys', 'XilinxUnisimLibrary', 'Sky130Cell', 'Zachjs',
          'Sky130Udp', 'YosysOldTests', 'YosysBigSim', 'black-parrot-2024']
load = lambda p: json.load(open(p, encoding='utf-8', errors='surrogateescape'))
tests = [l.strip() for l in open(V2 / 'tests_new.txt', encoding='utf-8') if l.strip()]
gold, gt = load(V2 / 'golden/final.json'), load(V2 / 'gtest/gtest.json')
L, P = {}, {}
for f in glob.glob(str(V2 / 'data/logs.*.json')):
    L.update(load(f))
for f in glob.glob(str(HERE / 'purpose/batch*.json')):
    P.update(load(f))
cpp = collections.defaultdict(list)
for k, r in gt.items():
    cpp[r['test']].append(r)
RES = {'SAME': 'same log', 'WINDOWS': 'same log except Windows spelling', 'DIFF': 'different log', None: 'not run'}


def group(t):
    f = t.split('/')[0]
    if re.match(r'Google/chapter-\d+/', t):
        return 'chapter' if t in cpp else 'Chapter test without a C++ program'
    if f == 'Google':
        return '/'.join(t.split('/')[:2])
    if f in SUITES:
        return f
    if f in ('ErrorCatalog', 'CmdArgs', 'NetsAndVariables', 'Sequence'):
        return f
    return 'area: ' + P[t]['area']


rows = []
for t in tests:
    r, g = gold.get(t), group(t)
    n = C()
    for k, v in L[t]['count'].items():
        n[k.split(':')[0]] += v
    p = P.get(t, {})
    q = cpp.get(t, [])
    rows.append({'test': t, 'group': g, 'purpose': p.get('purpose', ''), 'clause': p.get('clause', ''), 'area': p.get('area', ''),
                 'kind': p.get('kind', ''), 'result': RES[r['kind'] if r else None], 'exit': (r or {}).get('exit') or '',
                 'fatal': n['FTL'], 'syntax': n['SNT'], 'error': n['ERR'], 'warning': n['WRN'], 'programs': len(q),
                 'pass': sum(x['PASS'] for x in q), 'skipped': sum(x['SKIP'] for x in q), 'fail': sum(x['FAIL'] for x in q)})
out = [r for r in rows if r['group'] != 'chapter']


def total(rs):
    return {'tests': len(rs), 'result': dict(C(r['result'] for r in rs)), 'with_cpp': sum(r['programs'] > 0 for r in rs),
            'programs': sum(r['programs'] for r in rs), 'pass': sum(r['pass'] for r in rs), 'skipped': sum(r['skipped'] for r in rs),
            'fail': sum(r['fail'] for r in rs), 'kind': dict(C(r['kind'] for r in rs)), 'no_msg': sum(not (r['fatal'] + r['syntax'] + r['error'] + r['warning']) for r in rs),
            'no_error': sum(not (r['fatal'] + r['syntax'] + r['error']) for r in rs), 'syntax': sum(r['syntax'] > 0 for r in rs), 'fatal': sum(r['fatal'] > 0 for r in rs)}


G = {}
for g in sorted({r['group'] for r in rows}):
    G[g] = total([r for r in rows if r['group'] == g])
sub = {}
for s in SUITES + ['Google/generic', 'Google/generated', 'Google/testbenches', 'NetsAndVariables']:
    d = collections.defaultdict(list)
    for r in out:
        if r['test'].startswith(s + '/'):
            d[r['test'][len(s) + 1:].split('/')[0]].append(r)
    if 1 < len(d) < 60:
        sub[s] = {k: len(v) for k, v in sorted(d.items(), key=lambda x: -len(x[1]))}
res = {'all': total(rows), 'outside': total(out), 'chapter': total([r for r in rows if r['group'] == 'chapter']), 'groups': G, 'sub': sub,
       'suites': total([r for r in out if r['group'] in SUITES]), 'own': total([r for r in out if r['test'] in P]),
       'families': len({r['test'].split('/')[0] for r in out if r['test'] in P})}
json.dump(res, open(HERE / 'rest.json', 'w'), indent=1)
json.dump(rows, open(HERE / 'rows.json', 'w'), indent=0)
with open(HERE / 'tests-outside-reports.csv', 'w', newline='', encoding='utf-8') as f:
    w = csv.writer(f, lineterminator='\n')
    w.writerow(['test', 'group', 'what it is for', 'main clause', 'kind', 'golden log on Windows', 'HLC exit code', 'fatal errors', 'syntax errors',
                'errors', 'warnings', 'C++ programs', 'cases passed', 'cases skipped', 'cases failed'])
    for r in out:
        w.writerow([r['test'], r['group'].replace('area: ', ''), r['purpose'], r['clause'], r['kind'], r['result'], r['exit'], r['fatal'], r['syntax'], r['error'],
                    r['warning'], r['programs'], r['pass'], r['skipped'], r['fail']])
if __name__ == '__main__':
    for k in ('all', 'outside', 'chapter', 'suites', 'own'):
        print(k, res[k])
    for g, r in sorted(G.items(), key=lambda x: -x[1]['tests']):
        print(g, '|', r['tests'], '| cpp', r['with_cpp'], r['programs'], 'pass', r['pass'], 'skip', r['skipped'], 'fail', r['fail'], '|', r['result'], '| no error', r['no_error'], 'syntax', r['syntax'], 'fatal', r['fatal'], r['kind'])
    print(json.dumps(sub))
