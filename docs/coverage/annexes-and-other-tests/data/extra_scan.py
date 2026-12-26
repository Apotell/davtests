"""The tests of extra_trees.py whose tree is larger than one log file: HLC starts a new file every 50 MB (hlc.1.log holds the
older part). They are run once more and all parts are read, in order. Keeps data/trees/<test>.scan.json.gz.

Usage: python extra_scan.py [workers]     Tests that have a result are skipped.
"""
import gzip, json, os, re, shutil, subprocess, sys, time
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
sys.path.insert(0, str(HERE))
from treescan import Trees
HLC, OUT, TMP = REPO / 'build/bin/hlc.exe', HERE / 'data/trees', HERE / 'data/tmp'
env = dict(os.environ, PATH=os.pathsep.join([str(REPO / 'build/bin'), str(REPO / 'build/lib'), os.environ['PATH']]))


def cut(f):
    with gzip.open(f) as g:
        return not g.read(5) == b'*****'


def one(t):
    d, name = REPO / 'hlc' / t, t.replace('/', '__')
    cmd = ' '.join(l for l in next(d.glob('*.hlc')).read_text(encoding='utf-8', errors='replace').splitlines() if not l.lstrip().startswith('#'))
    args = re.sub(r'-mt\s+(max|\d+)|-writepp', '', cmd).replace('${HLC_DIR}', REPO.as_posix()).split()
    o, t0 = TMP / name, time.time()
    shutil.rmtree(o, ignore_errors=True)
    r = subprocess.run([str(HLC), *args, '-d', 'ast', '-mt', '0', '-nostdout', '-o', o.as_posix()], cwd=d, env=env, stdout=subprocess.DEVNULL,
                       stderr=subprocess.DEVNULL, creationflags=subprocess.BELOW_NORMAL_PRIORITY_CLASS).returncode
    parts = sorted((p for p in o.glob('hlc*.log') if re.fullmatch(r'hlc(\.\d+)?\.log', p.name)), key=lambda p: -int(re.search(r'\.(\d+)\.log', p.name)[1]) if p.name != 'hlc.log' else 0)
    s, first = Trees(), b''
    for p in parts:
        data = p.read_bytes()
        first = first or data[:5]
        s.feed(data)
    res = dict(s.result(), exit=r, parts=[p.name for p in parts], mb=round(sum(p.stat().st_size for p in parts) / 1e6), complete=first == b'*****')
    shutil.rmtree(o, ignore_errors=True)
    with gzip.open(OUT / (name + '.scan.json.gz'), 'wt') as g:
        json.dump(res, g)
    print('%-70s exit %s %5.1f s, %d log files, %d MB, complete %s, %d trees' % (t, r, time.time() - t0, len(parts), res['mb'], res['complete'], res['trees']), flush=True)


if __name__ == '__main__':
    names = {l.strip().replace('/', '__'): l.strip() for l in open(HERE / 'tests_new.txt', encoding='utf-8') if l.strip()}
    todo = [names[f.name[:-7]] for f in sorted(OUT.glob('*.log.gz'), key=lambda f: f.stat().st_size) if cut(f) and not (OUT / (f.name[:-7] + '.scan.json.gz')).exists()]
    print(len(todo), 'tests')
    with ProcessPoolExecutor(int(sys.argv[1]) if len(sys.argv) > 1 else 4) as p:
        list(p.map(one, todo))
    print('done')
