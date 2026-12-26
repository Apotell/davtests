"""Tests that declare a non-ANSI output port with a variable type: "output reg q;" (list_of_variable_port_identifiers)."""
import glob, gzip, json, re, sys
from pathlib import Path
from bytext import CMT
HERE = Path(__file__).resolve().parent
part, parts = int(sys.argv[1]), int(sys.argv[2])
L = {}
for f in glob.glob(str(HERE.parent / 'data/logs.*.json')):
    L.update(json.load(open(f)))
ts = sorted(t for t, o in L.items() if 'Output_declaration' in o['kinds'])[part::parts]
out = []
RX = re.compile(r';\s*output\s+(?:var\s+)?(?:reg|logic|integer|bit|time|real|int|byte)\b[^;()]*;')
for t in ts:
    f = HERE.parent / 'golden/pp' / (t.replace('/', '__') + '.gz')
    if f.exists() and f.stat().st_size < 2_000_000:
        m = RX.search(CMT.sub(' ', gzip.open(f, 'rt', encoding='utf-8', errors='surrogateescape').read()))
        if m:
            out.append([t, re.sub(r'\s+', ' ', m.group(0))[1:150]])
json.dump({'list_of_variable_port_identifiers': out}, open(HERE / ('bytext3.%d.json' % part), 'w'))
print(part, len(ts), len(out), out[:2])
