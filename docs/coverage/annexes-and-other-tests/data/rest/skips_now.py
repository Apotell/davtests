"""Merge the skipped cases (skips.json), what each one says is missing (gaps/) and the run with the skips switched off.

Reads  skips.json, gaps/gaps<0-3>.json (read from the tests, their logs and the standard), gaps/corrections.json (entries
       corrected later against the logs) and ../unskip/run/*.xml.
       ../unskip/byhand.json: 13 cases whose check sits in a helper function; unskip.py leaves them, so byhand.py cut their skip.
Writes skips_now.json: per case theme, clause, gap, the chapter report that has it ("none" if no report has it), and
       now = FAIL or PASS (the result with the skip off), CONDITION (the skip is inside an if, which still holds in the run)
       or NO CHECK (nothing stands behind the skip).
"""
import collections, json, re
import xml.etree.ElementTree as ET
from pathlib import Path

HERE = Path(__file__).resolve().parent
load = lambda p: json.load(open(HERE / p, encoding='utf-8'))
S, C, G = load('skips.json'), load('gaps/corrections.json'), {}
for i in range(4):
    G.update(load('gaps/gaps%d.json' % i))
res, fail = {}, {}
for x in (HERE.parent / 'unskip/run').glob('*.xml'):
    for tc in ET.parse(x).iter('testcase'):
        k, f = (x.stem, tc.get('name')), tc.find('failure')
        res[k] = 'FAIL' if f is not None else 'SKIP' if tc.find('skipped') is not None else 'PASS'
        if f is not None:
            fail[k] = re.sub(r'\s+', ' ', f.get('message') or f.text or '')
BY = {int(k): v for k, v in load('../unskip/byhand.json').items()}
G9 = load('../gtest/gtest.json')
SKIP = re.compile(r'GTEST_SKIP\(\)(?:\s*<<\s*(?:"(?:[^"\\]|\\.)*"\s*)+)*;')


def behind(s):
    """What stands behind a skip that no run switched off."""
    t = (HERE.parents[3] / G9[s['program']]['cpp']).read_text(encoding='utf-8')
    a = t.index('{', re.search(r'TEST_F\(\s*\w+\s*,\s*%s\s*\)' % re.escape(s['case']), t).end()) + 1
    body, k = SKIP.subn('', re.sub(r'//[^\n]*', '', t[a:t.index('\n}', a)]))
    assert k, s['case']
    assert not body.strip() or re.search(r'if\s*\(', body), (s['program'], s['case'])
    return 'CONDITION' if body.strip() else 'NO CHECK'


for s in S:
    g, k = G.get(str(s['id'])), (s['program'], s['case'])
    s['now'] = BY[s['id']]['now'] if s['id'] in BY else res[k] if res[k] != 'SKIP' else behind(s)
    s['theme'], s['report'] = (g['theme'], g['report']) if g else ('Simulation only', '')
    s['gap'], s['clause'] = (g['gap'], g['clause']) if g else ('', '')
    s['failure'] = BY[s['id']]['failure'] if s['id'] in BY else fail.get(k, '')
    s.update(C.get(str(s['id']), {}))
json.dump(S, open(HERE / 'skips_now.json', 'w', encoding='utf-8'), indent=1, ensure_ascii=False)
print(len(S), collections.Counter(s['now'] for s in S), collections.Counter(s['theme'] for s in S))
