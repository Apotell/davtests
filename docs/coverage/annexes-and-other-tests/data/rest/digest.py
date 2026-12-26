"""Compact digests of the tests written for HLC (not from other projects' suites), for reading what each is for.

Writes rest/digest/batch<i>.txt. A digest holds the command-line options, the sources without comments (cut), the
comment and case names of the C++ program and HLC's first messages.
"""
import collections, glob, json, re, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
V2, REPO = HERE.parent, HERE.parents[3]
BATCHES = int(sys.argv[1]) if len(sys.argv) > 1 else 6
EXTERNAL = {'Verilator', 'Icarus', 'YosysTests', 'UtdSV', 'YosysTestSuite', 'Yosys', 'XilinxUnisimLibrary', 'Sky130Cell', 'Zachjs',
            'Sky130Udp', 'YosysOldTests', 'YosysBigSim', 'black-parrot-2024'}
tests = [l.strip() for l in open(V2 / 'tests_new.txt', encoding='utf-8') if l.strip()]
todo = [t for t in tests if t.split('/')[0] not in EXTERNAL | {'Google'}]
L = {}
for f in glob.glob(str(V2 / 'data/logs.*.json')):
    L.update(json.load(open(f)))
CMT = re.compile(r'//[^\n]*|/\*.*?\*/', re.S)
SRC = ('.sv', '.v', '.svh', '.vh', '.sva', '.pkg', '.inc', '.map', '.svi')


def sources(t):
    d = REPO / 'hlc' / t
    cmd = ' '.join(re.sub(r'^\s*#.*$', '', p.read_text(encoding='utf-8', errors='replace'), flags=re.M) for p in d.glob('*.hlc')).split()
    wd, files, opts, i = d, [], [], 0
    while i < len(cmd):
        a = cmd[i]
        if a == '-wd' and i + 1 < len(cmd):
            p = cmd[i + 1].replace('${HLC_DIR}', str(REPO))
            wd = Path(p) if ':' in p[:3] else d / p
            i += 2
            continue
        if a == '-d' and i + 1 < len(cmd) and cmd[i + 1] in ('ast', 'db', 'inst', 'hldb', 'cache', 'dbstats'):
            i += 2
            continue
        if a.lower().endswith(SRC) and not a.startswith(('+', '-')):
            files.append(wd / a)
        elif a in ('-nobuiltin', '-parse', '-elab', '-mt', 'max', '0', '-writepp', '-nostdout') and a != '-parse':
            pass
        else:
            opts.append(a)
        i += 1
    return opts, files, wd


out = []
for t in todo:
    opts, files, wd = sources(t)
    s = ['### ' + t, 'options: ' + (' '.join(opts)[:300] or '-')]
    size = sum(f.stat().st_size for f in files if f.is_file())
    s.append('sources: %d files, %d bytes: %s' % (len(files), size, ', '.join(f.name for f in files[:12])))
    for c in sorted((REPO / 'hlc' / t).glob('test_*.cpp')):
        x = c.read_text(encoding='utf-8', errors='replace')
        body = re.sub(r'^\s*/\*.*?\*/', '', x, count=1, flags=re.S)
        com = ' '.join(re.sub(r'^\s*//+ ?', '', l) for l in body.split('#include')[0].splitlines() if l.strip().startswith('//'))
        if not com:
            m = re.search(r'((?:^\s*//.*\n)+)\s*(?:class|struct|TEST)', body, re.M)
            com = ' '.join(re.sub(r'^\s*//+ ?', '', l) for l in m.group(1).splitlines()) if m else ''
        s.append('C++ comment: ' + re.sub(r'\s+', ' ', com)[:500])
        s.append('C++ cases: ' + ', '.join(re.findall(r'TEST_F\s*\(\s*\w+\s*,\s*(\w+)', x)[:14]))
    left = 1500
    for f in files[:4]:
        if left <= 0 or not f.is_file():
            continue
        x = CMT.sub('', f.read_text(encoding='utf-8', errors='replace'))
        x = '\n'.join(re.sub(r'\s+', ' ', l).strip() for l in x.splitlines() if l.strip())
        s.append('--- ' + f.name)
        s.append(x[:left] + (' ...' if len(x) > left else ''))
        left -= len(x)
    msgs = [m for m in L[t]['msgs'] if m[0] != 'WRN']
    if msgs:
        s.append('HLC messages: %d; ' % len(msgs) + ' | '.join('%s:%s %s' % (m[0], m[1], m[4][:110]) for m in msgs[:3]))
    out.append((t, '\n'.join(s) + '\n'))
total = sum(len(x) for _, x in out)
(HERE / 'digest').mkdir(exist_ok=True)
for f in (HERE / 'digest').glob('batch*.txt'):
    f.unlink()
part, acc, names = [[] for _ in range(BATCHES)], 0, collections.defaultdict(list)
for t, x in out:
    b = min(BATCHES - 1, int(acc * BATCHES / total))
    part[b].append(x)
    names[b].append(t)
    acc += len(x)
for b, xs in enumerate(part):
    (HERE / 'digest' / ('batch%d.txt' % b)).write_text('\n'.join(xs), encoding='utf-8')
json.dump({str(b): v for b, v in names.items()}, open(HERE / 'digest/names.json', 'w'), indent=0)
print(len(out), 'tests,', total, 'characters', [len(v) for v in names.values()])
