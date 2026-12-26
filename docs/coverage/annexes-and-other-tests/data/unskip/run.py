"""Runs the programs of build/bin (copies of the suite's programs with their GTEST_SKIP()s disabled), each from its own
test folder in the repository, and keeps their logs and XML reports in run/.   Usage: python run.py [workers]"""
import json, os, subprocess, sys, tempfile, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
HERE = Path(__file__).resolve().parent
REPO = HERE.parents[3]
G = json.load(open(HERE.parent / 'gtest/gtest.json'))
RUN = HERE / 'run'
RUN.mkdir(exist_ok=True)


def one(exe):
    stem = exe.stem
    if (RUN / (stem + '.exit')).exists():
        return stem, 'kept', 0
    tmp = tempfile.mkdtemp(prefix='us_')
    env = dict(os.environ, TEMP=tmp, TMP=tmp, PATH=os.pathsep.join([str(REPO / 'build/bin'), str(REPO / 'build/lib'), os.environ['PATH']]))
    t = time.time()
    try:
        p = subprocess.run([str(exe), '--gtest_output=xml:' + str(RUN / (stem + '.xml'))], cwd=(REPO / G[stem]['cpp']).parent, env=env, stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, timeout=600, creationflags=subprocess.BELOW_NORMAL_PRIORITY_CLASS)
        code, out = p.returncode, p.stdout
    except subprocess.TimeoutExpired as e:
        code, out = 'TIMEOUT', e.stdout or b''
    (RUN / (stem + '.log')).write_bytes(out)
    (RUN / (stem + '.exit')).write_text(str(code))
    return stem, code, time.time() - t


if __name__ == '__main__':
    exes = sorted((HERE / 'build/bin').glob('test_*.exe'))
    with ThreadPoolExecutor(int(sys.argv[1]) if len(sys.argv) > 1 else 6) as p:
        for stem, code, sec in p.map(one, exes):
            if code not in (0, 1) or sec > 30:
                print(stem, code, round(sec))
    print(len(exes), 'programs', {c: sum(1 for e in exes if (RUN / (e.stem + '.exit')).read_text() == c) for c in {(RUN / (e.stem + '.exit')).read_text() for e in exes}})
