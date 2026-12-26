"""Message codes that scripts/event_coverage.py does not count as checked although a C++ program looks for them: the test is left out
(scripts/event_blacklist.txt), or the program looks through a helper function. For each code it calls not checked, pending or dead: the C++ programs that look for it with findEvent()
or a similar call, and the number of stored logs that hold it. Writes event/excluded.json. Usage: python excluded.py
"""
import collections, json, re
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[3]
EV = json.load(open(HERE / 'event/event_coverage.json', encoding='utf-8'))
want = {x['name']: x for x in EV['byCode'] if x['bucket'] != 'Checked'}
name = re.compile(r'EventType::(%s)\b' % '|'.join(want))
tag = {str(x['number']): x['name'] for x in want.values()}
code = re.compile(r'(?m)^\s*(?:\[[^\]]*\]\s*)?\[[A-Z]{3}:[A-Z]{2}(%s)\]' % '|'.join(tag))
progs, logs = collections.defaultdict(set), collections.defaultdict(set)
for p in (REPO / 'hlc').rglob('test_*.cpp'):
    t = re.sub(r'//[^\n]*|/\*.*?\*/', '', p.read_text(encoding='utf-8', errors='replace'), flags=re.S)
    for m in name.finditer(t):
        progs[m.group(1)].add(p.parent.relative_to(REPO / 'hlc').as_posix())
for p in (REPO / 'hlc').rglob('*.log'):
    for m in code.finditer(p.read_text(encoding='utf-8', errors='replace')):
        logs[tag[m.group(1)]].add(p.parent.relative_to(REPO / 'hlc').as_posix())
r = {k: {'code': '%s:%s' % (x['severity'], x['number']), 'bucket': x['bucket'], 'programs': sorted(progs[k]), 'logs': len(logs[k]), 'log_examples': sorted(logs[k])[:5]}
     for k, x in want.items() if progs[k] or logs[k]}
json.dump(r, open(HERE / 'event/excluded.json', 'w', encoding='utf-8'), indent=1)
for k, v in r.items():
    print(v['code'], k, v['bucket'], '| programs', v['programs'][:3], '| logs', v['logs'], v['log_examples'][:2])
