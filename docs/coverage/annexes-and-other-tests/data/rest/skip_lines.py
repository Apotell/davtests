"""For each skipped case that expects a message: the messages HLC gives on the lines the case names (from the stored-log run).
An error on such a line may mean that HLC reports the rule in other words, so that the skip reason is out of date.
Usage: python skip_lines.py   (prints one block per case; reads skips_now.json, ../data/logs.*.json and the C++ programs)
"""
import glob, json, re
from pathlib import Path

HERE = Path(__file__).resolve().parent
V, REPO = HERE.parent, HERE.parents[3]
load = lambda p: json.load(open(p, encoding='utf-8'))
S, G, L = load(HERE / 'skips_now.json'), load(V / 'gtest/gtest.json'), {}
for f in glob.glob(str(V / 'data/logs.*.json')):
    L.update(load(f))
n = 0
for s in S:
    if s['theme'] in ('Not a gap', 'Simulation only'):
        continue
    t = (REPO / G[s['program']]['cpp']).read_text(encoding='utf-8')
    consts = {k: int(v) for k, v in re.findall(r'constexpr\s+(?:static\s+)?(?:inline\s+)?\w+\s+(k\w+)\s*=\s*(\d+)', t)}
    a = re.search(r'TEST_F\(\s*\w+\s*,\s*%s\s*\)' % re.escape(s['case']), t).end()
    b = re.sub(r'"(?:[^"\\]|\\.)*"', lambda m: m.group(0) if len(m.group(0)) < 40 else '""', t[a:t.index('\n}', a)])
    want = set()
    for m in re.finditer(r'(findEvent|anyEvent|hasEvent|countEvents|\w*(?:Report|Diagnos|Event|Reject|Error)\w*)\(([^;]*?)\)(?=\s*[,;)])', b):
        args = re.sub(r'"[^"]*"|\{[^}]*\}|EventType::\w+', '', m.group(2))
        want |= {int(x) for x in re.findall(r'\b(\d+)\b', args)[:2]} | {consts[x] for x in re.findall(r'\bk\w+', args) if x in consts}
    if not want:
        continue
    hit = sorted({'%s:%s %s:%s %s' % (m[0], m[1], m[2].rsplit('/', 1)[-1], m[3], m[4].split('\n')[0][:110]) for m in L[s['test']]['msgs']
                  if m[0] in ('ERR', 'SNT', 'FTL') and m[3] in want})
    if hit:
        n += 1
        print('## %d %s %s [%s, %s]\n   says: HLC %s\n   lines %s: %s' % (s['id'], s['program'], s['case'], s['clause'], s['report'], s['gap'][:200], sorted(want)[:6], ' // '.join(hit[:4])))
print(n, 'cases with an error on a line they name')
