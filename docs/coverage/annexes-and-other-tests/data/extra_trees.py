"""Run HLC with "-d ast" on the tests whose own command file does not ask for the syntax tree, so that Annex A can be
measured on every test. Nothing is compared: only the trees of these runs are used (data/trees/<test>.log.gz).

Usage: python extra_trees.py [workers]     Tests that have a result are skipped. CmdArgs tests are left out: they
are about options and all compile the same few lines.
"""
import glob, gzip, json, os, re, shutil, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import psutil
HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
sys.path.insert(0, str(REPO / 'scripts'))
HLC = REPO / 'build/bin/hlc.exe'
OUT, TMP = HERE / 'data/trees', HERE / 'data/tmp'
OUT.mkdir(parents=True, exist_ok=True)
psutil.Process().nice(psutil.BELOW_NORMAL_PRIORITY_CLASS)
env = dict(os.environ, PATH=os.pathsep.join([str(REPO / 'build/bin'), str(REPO / 'build/lib'), os.environ['PATH']]))
L = {}
for f in glob.glob(str(HERE / 'data/logs.*.json')):
    L.update(json.load(open(f)))
todo = [t for t, o in sorted(L.items()) if not o['own_trees' if 'own_trees' in o else 'trees'] and not t.startswith('CmdArgs/')
        and not (OUT / (t.replace('/', '__') + '.log.gz')).exists()]


def one(t):
    d = REPO / 'hlc' / t
    f = next(d.glob('*.hlc'))
    cmd = ' '.join(l for l in f.read_text(encoding='utf-8', errors='replace').splitlines() if not l.lstrip().startswith('#'))
    args = re.sub(r'-mt\s+(max|\d+)|-writepp', '', cmd).replace('${HLC_DIR}', REPO.as_posix()).split()
    o = TMP / t.replace('/', '__')
    shutil.rmtree(o, ignore_errors=True)
    t0 = time.time()
    try:
        r = subprocess.run([str(HLC), *args, '-d', 'ast', '-mt', '0', '-nostdout', '-o', o.as_posix()], cwd=d, env=env,
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=400).returncode
    except subprocess.TimeoutExpired:
        r = 'timeout'
    log = o / 'hlc.log'
    if log.exists() and r != 'timeout':
        with gzip.open(OUT / (t.replace('/', '__') + '.log.gz'), 'wb', compresslevel=3) as g:
            g.write(log.read_bytes())
    size = log.stat().st_size if log.exists() else 0
    shutil.rmtree(o, ignore_errors=True)
    print('%-70s exit %s %5.1f s %d KB' % (t, r, time.time() - t0, size // 1024), flush=True)
    return r


if __name__ == '__main__':
    with ThreadPoolExecutor(int(sys.argv[1]) if len(sys.argv) > 1 else 4) as p:
        r = list(p.map(one, todo))
    print('done', len(r), 'tests', {x: r.count(x) for x in set(map(str, r))})
