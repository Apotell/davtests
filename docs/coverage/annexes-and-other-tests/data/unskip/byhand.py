"""The skipped cases whose check is behind a helper function: scripts/unskip.py leaves them skipped, so their GTEST_SKIP() is
cut here by hand (in the copies under src/), in the case or in the helper it calls, the programs are built again and run,
and the results go to byhand.json.
Usage: python byhand.py
"""
import json, os, re, subprocess, tempfile
import xml.etree.ElementTree as ET
from pathlib import Path
HERE = Path(__file__).resolve().parent
REPO = HERE.parents[3]
G = json.load(open(HERE.parent / 'gtest/gtest.json', encoding='utf-8'))
S = {s['id']: s for s in json.load(open(HERE.parent / 'rest/skips_now.json', encoding='utf-8'))}
IDS = (106, 146, 148, 149, 166, 167, 184, 185, 187, 188, 189, 190, 191)
HELPER = {148: 'void checkConfig(', 149: 'void checkConfig(', 189: 'void ExpectReportedAsError(', 190: 'void ExpectReportedAsError(', 191: 'void ExpectReportedAsError('}
SKIP = re.compile(r'\n[ \t]*GTEST_SKIP\(\)(?:\s*<<\s*(?:"(?:[^"\\]|\\.)*"\s*)+)*;')
for i in IDS:
    s = S[i]
    f = HERE / 'src' / G[s['program']]['cpp']
    t = f.read_text(encoding='utf-8')
    a = re.search(r'TEST_F\(\s*\w+\s*,\s*%s\s*\)' % re.escape(s['case']), t).end()
    for a, end in [(a, '\n}')] + ([(t.index(HELPER[i]), '\n  }\n')] if i in HELPER else []):
        b = t.index(end, a)
        t = t[:a] + SKIP.sub('', t[a:b]) + t[b:]
    if t != f.read_text(encoding='utf-8'):
        f.write_text(t, encoding='utf-8', newline='\n')
progs = sorted({S[i]['program'] for i in IDS})
p = subprocess.run([str(REPO.parent / 'ninja-win/ninja.exe'), '-C', str(HERE / 'build'), '-j', '4', *progs], capture_output=True, text=True)
print(p.stdout[-300:], p.returncode)
out = {}
for g in progs:
    exe = HERE / 'build/bin' / (g + '.exe')
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        env = dict(os.environ, TEMP=tmp, TMP=tmp, PATH=os.pathsep.join([str(REPO / 'build/bin'), str(REPO / 'build/lib'), os.environ['PATH']]))
        x = Path(tmp) / 'r.xml'
        subprocess.run([str(exe), '--gtest_output=xml:' + str(x)], cwd=(REPO / G[g]['cpp']).parent, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT, timeout=100)
        for tc in ET.parse(x).iter('testcase'):
            f = tc.find('failure')
            r = 'FAIL' if f is not None else 'SKIP' if tc.find('skipped') is not None else 'PASS'
            for i in IDS:
                if (S[i]['program'], S[i]['case']) == (g, tc.get('name')):
                    out[i] = {'program': g, 'case': tc.get('name'), 'now': r, 'failure': re.sub(r'\s+', ' ', f.get('message') or '') if f is not None else ''}
json.dump(out, open(HERE / 'byhand.json', 'w', encoding='utf-8'), indent=1)
for i, v in sorted(out.items()):
    print(i, v['now'], v['program'], v['case'], '|', v['failure'][:330])
