"""Run the suite tests that have a syntax error once more with -sverilog and count the syntax errors before and after."""
import collections, concurrent.futures, glob, json, os, re, subprocess
from pathlib import Path
R = Path('<davtests>'); V = R / 'out/coverage-report/v2'; W = V / 'data/tmp/svrun'
L = {}
for f in glob.glob(str(V / 'data/logs.*.json')): L.update(json.load(open(f, encoding='utf-8')))
SUITES = ('Verilator', 'YosysTestSuite', 'Yosys', 'YosysTests', 'Zachjs', 'Icarus', 'UtdSV', 'Sky130Udp', 'XilinxUnisimLibrary', 'Sky130Cell')
todo = [t for t, v in L.items() if t.split('/')[0] in SUITES and any(m[1] == 'PA1510' for m in v['msgs'])]
env = dict(os.environ, PATH=str(R / 'build/bin') + ';' + str(R / 'build/lib') + ';' + os.environ['PATH'])
def run(t):
    d = R / 'hlc' / t
    h = next(d.glob('*.hlc'), None) or next((R / 'hlc' / t).parent.glob(Path(t).name + '.hlc'), None)
    cmd = h.read_text(encoding='utf-8').split()
    cmd = [str((h.parent / c).resolve()).replace('\\', '/') if c.startswith('../') else c for c in cmd]
    out = W / t.replace('/', '__'); out.mkdir(parents=True, exist_ok=True)
    res = {}
    for name, extra in (('as is', []), ('sverilog', ['-sverilog'])):
        o = out / name.replace(' ', ''); o.mkdir(exist_ok=True)
        p = subprocess.run([str(R / 'build/bin/hlc.exe')] + cmd + extra, cwd=o, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=300)
        s = p.stdout.decode('utf-8', 'replace')
        res[name] = {'exit': p.returncode, 'syntax': len(re.findall(r'^\[SNT', s, re.M)), 'err': len(re.findall(r'^\[(?:ERR|FTL)', s, re.M)), 'first': (re.findall(r'^\[SNT[^\n]*', s, re.M) or re.findall(r'^\[ERR[^\n]*', s, re.M) or [''])[0]}
    return t, dict(res, cmd=' '.join(h.read_text().split()))
with concurrent.futures.ThreadPoolExecutor(6) as p: r = dict(p.map(run, sorted(todo)))
json.dump(r, open(V / 'rest/sv_rerun.json', 'w', encoding='utf-8'), indent=1)
c = collections.defaultdict(collections.Counter)
for t, x in r.items():
    s = t.split('/')[0]; c[s]['tests'] += 1
    c[s]['no syntax error with -sverilog'] += not x['sverilog']['syntax']; c[s]['no error at all with -sverilog'] += x['sverilog']['exit'] == 0
    c[s]['as-is run has syntax error'] += bool(x['as is']['syntax']); c[s]['command has -sverilog already'] += '-sverilog' in x['cmd']
for s in c: print(s, dict(c[s]))
