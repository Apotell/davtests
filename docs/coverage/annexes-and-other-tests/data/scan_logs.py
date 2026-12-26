"""One pass over every test's log: syntax-tree node kinds, messages and model statistics.

Usage: python scan_logs.py <part> <parts>      -> data/logs.<part>.json
The log of the new run is used: golden/newlogs holds it for tests whose text differs from the stored log; for
the other tests the stored log is the same text. Trees of HLC's own built-in source are left out. A test whose own
command does not print the tree has it from an extra run: extra_trees.py, or extra_scan.py when HLC split the log.
"""
import gzip, json, re, sys
from pathlib import Path
from treescan import Trees
HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
part, parts = int(sys.argv[1]), int(sys.argv[2])
tests = [l.strip() for l in open(HERE / 'tests_new.txt', encoding='utf-8') if l.strip()]
MSG = re.compile(rb'^\[(FTL|SNT|ERR|WRN|NTE|INF):([A-Z]+\d+)\] (.*)$', re.M)
LOC = re.compile(r'^(\$\w+/)?(\S+?):(\d+):(\d+): ')
TREE = re.compile(rb'^AST_DEBUG_BEGIN$.*?^AST_DEBUG_END$', re.M | re.S)
out = {}
for t in tests[part::parts]:
    name = t.replace('/', '__')
    new = HERE / 'golden/newlogs' / (name + '.log.gz')
    p = REPO / 'hlc' / t / (t.rsplit('/', 1)[-1] + '.log')
    data = gzip.open(new).read() if new.exists() else p.read_bytes() if p.exists() else b''
    data = data.replace(b'\r\n', b'\n')
    own = bool(TREE.search(data))
    scan, tree = HERE / 'data/trees' / (name + '.scan.json.gz'), HERE / 'data/trees' / (name + '.log.gz')
    if own or not (scan.exists() or tree.exists()):
        s = Trees(); s.feed(data); s = s.result()
    elif scan.exists():
        s = json.load(gzip.open(scan, 'rt'))
        assert s['complete'], t
    else:
        s = Trees(); s.feed(gzip.open(tree).read()); s = s.result()
    # Messages before the model dump only: strings of the source can look like a message.
    msgs, count = [], {}
    for sev, code, txt in MSG.findall(TREE.sub(b'', data)):
        a, c = sev.decode(), code.decode()
        count[a + ':' + c] = count.get(a + ':' + c, 0) + 1
        if a in ('FTL', 'SNT', 'ERR') or (a == 'WRN' and count[a + ':' + c] <= 20):
            x = txt.decode('utf-8', 'replace')
            m = LOC.match(x)
            if len(msgs) < 3000:
                msgs.append([a, c, m.group(2) if m else '', int(m.group(3)) if m else 0, (x[m.end():] if m else x)[:300]])
    out[t] = {'own_trees': own, 'log': 'new' if new.exists() else 'stored', 'trees': s['trees'], 'kinds': s['kinds'], 'edges': s['edges'],
              'count': count, 'msgs': msgs}
json.dump(out, open(HERE / 'data' / ('logs.%d.json' % part), 'w'))
print(part, len(out), 'tests', sum(1 for o in out.values() if o['trees']), 'with a tree')
