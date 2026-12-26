"""Run every test_*.cpp program of the checkout, each from its own test folder, and record its cases.

Usage: python run_gtests.py [workers] [name filter]
Programs come from out/build-v2/bin (built against the HLC in build/); hlc.conf and share/ lie beside them
as in the HLC install, so they use the same package cache as hlc itself. Each worker has its own TEMP.
Writes run/<program>.log|.xml|.exit and gtest.json. A program that has an .exit file is not run again.
"""
import collections, glob, json, os, queue, re, subprocess, sys, tempfile, threading, time
import xml.etree.ElementTree as ET
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[3]
BIN, HLC, RUN = REPO / 'out/build-v2/bin', REPO / 'build', HERE / 'run'
RUN.mkdir(exist_ok=True)
workers = int(sys.argv[1]) if len(sys.argv) > 1 else 3
flt = re.compile(sys.argv[2]) if len(sys.argv) > 2 else None
todo, programs = queue.Queue(), {}
for c in sorted((REPO / 'hlc').rglob('test_*.cpp')):
    test = c.parent.relative_to(REPO / 'hlc').as_posix()
    programs[c.stem] = {'test': test, 'cpp': c.relative_to(REPO).as_posix()}
    if (flt is None or flt.search(test)) and not (RUN / (c.stem + '.exit')).exists() and (BIN / (c.stem + '.exe')).exists():
        todo.put((c.stem, c.parent))
total, done = todo.qsize(), collections.Counter()


def work(i):
    tmp = tempfile.mkdtemp(prefix='gt%d_' % i)
    env = dict(os.environ, TEMP=tmp, TMP=tmp)
    env['PATH'] = os.pathsep.join([str(HLC / 'bin'), str(HLC / 'lib'), env['PATH']])
    while True:
        try:
            stem, cwd = todo.get_nowait()
        except queue.Empty:
            return
        x, t = RUN / (stem + '.xml'), time.time()
        x.unlink(missing_ok=True)
        try:
            p = subprocess.run([str(BIN / (stem + '.exe')), '--gtest_output=xml:' + str(x)], cwd=cwd, env=env,
                               stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=1200,
                               creationflags=subprocess.BELOW_NORMAL_PRIORITY_CLASS)
            code, out = str(p.returncode), p.stdout
        except subprocess.TimeoutExpired as e:
            code, out = 'TIMEOUT', e.stdout or b''
        except OSError as e:
            code, out = 'OSERROR %s' % e, b''
        (RUN / (stem + '.log')).write_bytes(out)
        (RUN / (stem + '.exit')).write_text('%s\n%.1f\n' % (code, time.time() - t))
        done[code] += 1
        if sum(done.values()) % 100 == 0:
            print(sum(done.values()), '/', total, dict(done), flush=True)


ts = [threading.Thread(target=work, args=(i,)) for i in range(workers)]
[t.start() for t in ts]
[t.join() for t in ts]

for stem, r in programs.items():
    ex, x = RUN / (stem + '.exit'), RUN / (stem + '.xml')
    r['built'] = (BIN / (stem + '.exe')).exists()
    if not ex.exists():
        continue
    code, sec = ex.read_text().split('\n')[:2]
    r.update(exit=code, sec=float(sec), PASS=0, FAIL=0, SKIP=0, cases={})
    if x.exists():
        for tc in ET.parse(x).iter('testcase'):
            k = 'FAIL' if tc.find('failure') is not None or tc.find('error') is not None else \
                'SKIP' if tc.find('skipped') is not None or tc.get('status') == 'notrun' else 'PASS'
            r[k] += 1
            r['cases']['%s.%s' % (tc.get('classname'), tc.get('name'))] = k
json.dump(programs, open(HERE / 'gtest.json', 'w'), indent=0)
c = collections.Counter()
for r in programs.values():
    for k in ('PASS', 'FAIL', 'SKIP'):
        c[k] += r.get(k, 0)
print(len(programs), 'programs, built', sum(r['built'] for r in programs.values()), 'run', sum('exit' in r for r in programs.values()),
      collections.Counter(r.get('exit') for r in programs.values()), dict(c))
