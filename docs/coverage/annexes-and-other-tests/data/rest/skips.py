"""Skipped cases of the C++ programs outside the chapter folders, with the reason each gives (GTEST_SKIP)."""
import collections, json, re
import xml.etree.ElementTree as ET
from pathlib import Path
HERE = Path(__file__).resolve().parent
V2 = HERE.parent
gt = json.load(open(V2 / 'gtest/gtest.json'))
rows = {r['test']: r for r in json.load(open(HERE / 'rows.json'))}
out = []
for k, r in gt.items():
    if not r['SKIP'] or r['test'] not in rows or rows[r['test']]['group'] == 'chapter':
        continue
    x = V2 / 'gtest/run' / (k + '.xml')
    if not x.exists():
        print('no xml', k)
        continue
    for tc in ET.parse(x).getroot().iter('testcase'):
        s = tc.find('skipped')
        if s is not None:
            m = re.sub(r'^.*?test_[^\n]*?:\d+\s*', '', s.get('message') or '', count=1).strip()
            out.append({'test': r['test'], 'program': k, 'case': tc.get('name'), 'reason': re.sub(r'\s+', ' ', m)})
json.dump(out, open(HERE / 'skips.json', 'w'), indent=0)
print(len(out), 'skipped cases in', len({o['program'] for o in out}), 'programs')
print(collections.Counter(rows[o['test']]['group'] for o in out).most_common(40))
if __name__ == '__main__':
    for o in out:
        print(o['test'].split('/', 1)[-1] if o['test'].split('/')[0] == o['test'].split('/')[-1] else o['test'], '|', o['case'], '|', o['reason'][:230])
