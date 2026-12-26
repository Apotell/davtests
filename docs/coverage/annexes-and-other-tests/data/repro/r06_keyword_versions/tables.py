"""Which keywords HLC still reserves under each older `begin_keywords version (22.14).

For every version and every keyword of a newer table: is `integer <keyword>;` rejected inside a block of that version?
  alone  the block is the only one in the file
  later  a block of version 1800-2012 follows in the same file
Usage: python tables.py > tables.txt     (reads Tables 22-1 to 22-6 from a PDF-to-text copy of the standard)
"""
import os, re, subprocess, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[4]
LRM = HERE.parents[2] / 'lrm/lrm.txt'
VER = ['1364-1995', '1364-2001', '1364-2005', '1800-2005', '1800-2009', '1800-2012']
ENV = dict(os.environ, PATH=os.pathsep.join([str(REPO / 'build/bin'), str(REPO / 'build/lib'), os.environ['PATH']]))

lines = LRM.read_text(encoding='utf-8', errors='replace').split('\n')
table = {}
for i, l in enumerate(lines):
    m = re.match(r'\s*Table 22-([1-6])--IEEE Std \S+ (?:additional )?reserved keywords\s*$', l)
    if m:
        words = []
        for x in lines[i + 1:]:
            if re.match(r'\s*22\.14\.\d', x) or re.search(r'[A-Z].*[a-z]+ [a-z]+ [a-z]+ [a-z]+', x) and 'apply' not in x:
                break
            if not re.search(r'IEEE|apply|Table', x):
                words += re.findall(r'\b[a-z][a-z0-9_]*\b', x)
        table[VER[int(m.group(1)) - 1]] = words
assert [len(table[v]) for v in VER] == [102, 21, 1, 97, 23, 4], {v: len(w) for v, w in table.items()}


def rejected(job):
    version, word, how = job
    text = '`begin_keywords "%s"\nmodule m; integer %s; endmodule\n`end_keywords\n' % (version, word)
    if how == 'later':
        text += '`begin_keywords "1800-2012"\nmodule n; integer x; endmodule\n`end_keywords\n'
    with tempfile.TemporaryDirectory() as d:
        (Path(d) / 't.sv').write_text(text)
        out = subprocess.run([str(REPO / 'build/bin/hlc'), '-wd', '.', '-nobuiltin', '-timescale=1ns/1ns', 't.sv'], cwd=d, env=ENV, capture_output=True, text=True).stdout
    return bool(re.search(r'^\[(ERR|SNT|FTL)', out, re.M))


jobs = [(v, w, how) for i, v in enumerate(VER) for u in VER[i + 1:] for w in table[u] for how in ('alone', 'later')]
with ThreadPoolExecutor(6) as ex:
    result = dict(zip(jobs, ex.map(rejected, jobs)))
print('version     keywords that came with   alone: still reserved   later: still reserved   accepted as a name when alone')
for i, v in enumerate(VER):
    for u in VER[i + 1:]:
        a, b = (sum(result[v, w, how] for w in table[u]) for how in ('alone', 'later'))
        print('%-11s %-25s %3d of %-3d               %3d of %-3d               %s' % (v, u, a, len(table[u]), b, len(table[u]), ' '.join(w for w in table[u] if not result[v, w, 'alone']) or '-'))
