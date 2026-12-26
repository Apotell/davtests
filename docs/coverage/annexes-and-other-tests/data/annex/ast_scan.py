"""Count the syntax-tree node kinds that HLC prints (-d ast) in each test's log.

Usage: python ast_scan.py <part> <parts>      one part of the tests -> astparts/<part>.json
A test whose new log equals the stored one (golden/results) is read from the stored log, the others from
golden/newlogs. Lines are "  n<text> u<id> t<Kind> ...".
"""
import gzip, json, re, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
REPO = HERE.parents[3]
part, parts = int(sys.argv[1]), int(sys.argv[2])
tests = [l.strip() for l in open(HERE.parent / 'tests_new.txt', encoding='utf-8') if l.strip()]
NODE = re.compile(rb'^ *n<.*?> u<\d+> t<(\w+)>', re.M)
out = {}
for t in tests[part::parts]:
    name = t.rsplit('/', 1)[-1]
    new = HERE.parent / 'golden/newlogs' / (t.replace('/', '__') + '.log.gz')
    p = REPO / 'hlc' / t / (name + '.log')
    src = 'new' if new.exists() else 'stored'
    data = gzip.open(new).read() if new.exists() else p.read_bytes() if p.exists() else b''
    c = {}
    for k in NODE.findall(data):
        c[k] = c.get(k, 0) + 1
    out[t] = {'src': src, 'ast': b'AST_DEBUG_BEGIN' in data, 'n': {k.decode(): v for k, v in c.items()}}
(HERE / 'astparts').mkdir(exist_ok=True)
json.dump(out, open(HERE / 'astparts' / ('%d.json' % part), 'w'))
print(part, len(out), 'tests,', sum(o['ast'] for o in out.values()), 'with a tree,', len({k for o in out.values() for k in o['n']}), 'node kinds')
