"""Find the nesting depth at which HLC on Windows runs out of stack: nested ?: and nested if-else."""
import os, subprocess, sys, tempfile
from pathlib import Path
REPO = Path(__file__).resolve().parents[5]
HLC = REPO / 'build/bin/hlc.exe'
env = dict(os.environ, PATH=os.pathsep.join([str(REPO / 'build/bin'), str(REPO / 'build/lib'), os.environ['PATH']]))


def cond(n):
    return 'module m(input logic [15:0] s, output logic q);\n  assign q =\n' + ''.join("    (s == 16'd%d) ? 1'b1 :\n" % i for i in range(n)) + "    1'b0;\nendmodule\n"


def ifs(n):
    return 'module m(input logic [15:0] s, output logic q);\n  always_comb begin\n    q = 1\'b0;\n' + \
        ''.join("    if (s != 16'd%d)\n" % i for i in range(n)) + "      q = 1'b1;\n  end\nendmodule\n"


def elses(n):
    return 'module m(input logic [15:0] s, output logic q);\n  always_comb\n' + \
        ''.join("    if (s == 16'd%d) q = 1'b1; else\n" % i for i in range(n)) + "    q = 1'b0;\nendmodule\n"


def run(text, opts):
    with tempfile.TemporaryDirectory(dir=Path(__file__).parent) as d:
        (Path(d) / 't.sv').write_text(text)
        p = subprocess.run([str(HLC), '-nobuiltin', '-timescale=1ns/1ns', *opts, 't.sv', '-nostdout', '-o', 'out'], cwd=d, env=env,
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        return p.returncode & 0xffffffff


for name, f in (('nested ?:', cond), ('nested if', ifs), ('else-if chain', elses)):
    for opts in ([], ['-d', 'ast', '-d', 'db']):
        lo, hi = 1, 4096
        if run(f(hi), opts) == 0:
            print(name, opts, 'no failure up to', hi, flush=True)
            continue
        while hi - lo > 1:
            mid = (lo + hi) // 2
            c = run(f(mid), opts)
            lo, hi = (mid, hi) if c == 0 else (lo, mid)
        print(name, ' '.join(opts) or '(no -d)', '| last depth that works', lo, '| first that fails', hi, 'exit 0x%08X' % run(f(hi), opts), flush=True)
