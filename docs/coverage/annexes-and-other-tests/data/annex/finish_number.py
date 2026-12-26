"""finish_number stands only in $fatal(n, ...). HLC prints the first argument of every elaboration system task the same way,
so this finds the tests whose tree has a number right under a task named fatal. Writes finish_number.json.
"""
import glob, gzip, json, re
from pathlib import Path
HERE = Path(__file__).resolve().parent
V2, REPO = HERE.parent, HERE.parents[3]
TASK = re.compile(rb'^( *)n<> u<\d+> t<Elaboration_system_task>.*\r?\n((?:^\1 {2,}.*\r?\n?)+)', re.M)
L = {}
for f in glob.glob(str(V2 / 'data/logs.*.json')):
    L.update(json.load(open(f, encoding='utf-8')))
out, names = [], {}
for t in sorted(t for t, v in L.items() if 'Elaboration_system_task>INTEGRAL_NUMBER' in v['edges']):
    name = t.replace('/', '__')
    log, tree = REPO / 'hlc' / t / (t.rsplit('/', 1)[-1] + '.log'), V2 / 'data/trees' / (name + '.log.gz')
    data = log.read_bytes() if L[t]['own_trees'] else gzip.open(tree).read()
    for ind, body in TASK.findall(data):
        kid = re.findall(rb'^%s  n<(.*?)> u<\d+> t<(\w+)>' % ind, body, re.M)
        if len(kid) > 1 and kid[1][1] == b'INTEGRAL_NUMBER':
            names.setdefault(kid[0][0].decode(), set()).add(t)
print({k: sorted(v) for k, v in names.items()})
json.dump(sorted(names.get('fatal', [])), open(HERE / 'finish_number.json', 'w'), indent=1)
