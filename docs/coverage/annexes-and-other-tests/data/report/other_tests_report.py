"""Write other-tests.md: the report on the davtests content that no chapter report covers.

Every number is computed here from the collected results:
  gtest/gtest.json                 C++ programs: build, exit code, cases
  data/logs.<0-3>.json             the messages of every golden-log run
  rest/rest.json, rows.json        groups, purposes, results per test
  rest/skips_now.json              skipped cases: what is missing, and the result with the skip switched off
  rest/named.json, not_named.json  which chapter tests a chapter report describes
  rest/files.json, dupes.json      source files read by a test, tests that repeat another one
  rest/event/event_coverage.json   scripts/event_coverage.py
  rest/event/excluded.json         messages of the tests which event_coverage.py leaves out
  rest/sv_rerun.json               suite tests with a syntax error, run once more with -sverilog
Usage: python other_tests_report.py
"""
import collections, glob, json, re
from pathlib import Path

HERE = Path(__file__).resolve().parent
V = HERE.parent


def load(p):
    return json.load(open(V / p, encoding='utf-8'))


INFO, REST, ROWS = load('report/run_info.json'), load('rest/rest.json'), load('rest/rows.json')
ROW = {r['test']: r for r in ROWS}
SKIPS, NAMED, NOTN = load('rest/skips_now.json'), load('rest/named.json'), load('rest/not_named.json')
FILES, DUPES, EV = load('rest/files.json'), load('rest/dupes.json'), load('rest/event/event_coverage.json')
EXC, SVR = load('rest/event/excluded.json'), load('rest/sv_rerun.json')
GT = load('gtest/gtest.json')
LOGS = {}
for f in sorted(glob.glob(str(V / 'data/logs.*.json'))):
    LOGS.update(json.load(open(f, encoding='utf-8')))
ALL, OUT, CH = REST['all'], REST['outside'], REST['chapter']
G = {g: v for g, v in REST['groups'].items() if g != 'chapter'}
SAME, WIN, DIFF, NOT = 'same log', 'same log except Windows spelling', 'different log', 'not run'
ERR = ('FTL', 'SNT', 'ERR')

out = []


def w(s=''):
    out.append(s)


def n(x):
    return format(x, ',')


def code(names):
    return ', '.join('`%s`' % x for x in names)


def table(head, rows):
    w('| ' + ' | '.join(head) + ' |')
    w('|' + '---|' * len(head))
    for r in rows:
        assert len(r) == len(head), (head, r)
        w('| ' + ' | '.join((n(c) if isinstance(c, int) else str(c)).replace('|', '\\|').replace('\n', ' ') for c in r) + ' |')
    w()


def res(d, k):
    return d['result'].get(k, 0)


def repro(d):
    return res(d, SAME) + res(d, WIN)


def total(ds):
    t = {'tests': 0, 'with_cpp': 0, 'pass': 0, 'skipped': 0, 'fail': 0, 'result': collections.Counter()}
    for d in ds:
        for k in ('tests', 'with_cpp', 'pass', 'skipped', 'fail'):
            t[k] += d[k]
        t['result'].update(d['result'])
    return t


def errors(tests):
    return sum(1 for t in tests if any(m[0] in ERR for m in LOGS[t]['msgs']))


cut = lambda s, k: s if len(s) <= k else s[:k - 3].rstrip() + '...'
base = lambda t: t.rsplit('/', 1)[-1]
msg = lambda s: '`' + s.split('\n')[0].rstrip(',').replace('`', "'") + '`'

SUITES = ['Verilator', 'Icarus', 'YosysTests', 'UtdSV', 'YosysTestSuite', 'Yosys', 'XilinxUnisimLibrary', 'Sky130Cell', 'Zachjs', 'Sky130Udp',
          'YosysOldTests', 'YosysBigSim', 'black-parrot-2024']
OWN = [g for g in G if g.startswith('area: ') or g in ('CmdArgs', 'ErrorCatalog', 'NetsAndVariables', 'Sequence')]
S, O = total(G[s] for s in SUITES), total(G[g] for g in OWN)
assert (S['tests'], O['tests']) == (REST['suites']['tests'], REST['own']['tests'])
assert OUT['tests'] == S['tests'] + O['tests'] + sum(G[g]['tests'] for g in G if g not in SUITES and g not in OWN)
cmd = GT['test_CmdArgs']
cpp_out, pass_out, skip_out = OUT['with_cpp'] + 1, OUT['pass'] + cmd['PASS'], OUT['skipped'] + cmd['SKIP']
assert OUT['fail'] == 0 and sum(v['FAIL'] for v in GT.values()) == 0
ran, ok = OUT['tests'] - res(OUT, NOT), repro(OUT)
assert ran - ok == 3 and res(OUT, NOT) == 2
GAPS = [s for s in SKIPS if s['theme'] not in ('Not a gap', 'Simulation only')]
FREE = [s for s in GAPS if s['report'] == 'none']
SIM = [s for s in SKIPS if s['theme'] == 'Simulation only']
NG = [s for s in SKIPS if s['theme'] == 'Not a gap']
assert len(SKIPS) == OUT['skipped'] == 235 and skip_out == 235
NOW = collections.Counter(s['now'] for s in SKIPS)
assert set(NOW) == {'FAIL', 'PASS', 'CONDITION', 'NO CHECK'} and not any(s['now'] == 'PASS' for s in GAPS + SIM)
missing = [k for k, v in NAMED.items() if v == 'not named']
assert set(missing) == set(NOTN) and len(missing) == 97
m28 = sum(1 for k in missing if k.startswith('28/'))

# ---------------------------------------------------------------- head
w('# davtests content outside the coverage reports\n')
w('**Verdict.** %s of the %s davtests tests are in no chapter report. %s of them come from the test suites of other projects, and %s were written for HLC. '
  'With HLC %s built %s, %s of the %s tests that run on Windows give their stored log. The other three: two Verilator tests end HLC with a stack overflow, which their stored Linux logs do not show, '
  'and one test prints another syntax tree. No case of the %s C++ programs fails. Their skipped cases hold %d known gaps, and %d of these are in no chapter report. '
  'Six kinds of errors that HLC reports on suite tests are wrong, because the code is legal; the chapter reports have only a part of one of them (section 2). '
  'Separately, %d of the %s chapter programs are described in no chapter report; %d of them test clause 28.\n'
  % (n(OUT['tests']), n(ALL['tests']), n(S['tests']), n(O['tests']), INFO['hlc'], 'Dec 24 2026', n(ok), n(ran), n(cpp_out), len(GAPS), len(FREE), len(missing), n(CH['tests']), m28))
w('## Scope and method\n')
w('This report covers the tests, support files and source files of davtests that the reports of chapters 5 to 40 do not cover, and says what each group is for. No test was written or changed for it.\n')
table(['Item', 'Value'], [
    ['Product under test', 'HLC %s, built Dec 24 2026, on Windows 11' % INFO['hlc']],
    ['Test suite', 'davtests at commit %s (Dec 24 2026)' % INFO['suite_commit']],
    ['Tests counted', '%s: every command file (`.hlc`). %s have a stored log. The other two, SimpleParserTest/SimpleParserTestCache and wav-lpddr-hw/verif/run/Lpddr, are never run.' % (n(ALL['tests']), n(ALL['tests'] - res(ALL, NOT)))],
    ['Runs', 'Dec 26 2026: %s golden-log tests and all %s C++ programs' % (n(ALL['tests'] - res(ALL, NOT)), n(INFO['programs']))],
    ['Chapter tests', '%s: the tests under hlc/Google/chapter-N that have a C++ program, as in the chapter reports. One test in these folders, 24.7--program_exit_outside_program, has none and is counted in this report.' % n(CH['tests'])],
    ['Tests in this report', '%s: all other tests' % n(OUT['tests'])]])
w('**Two kinds of test**\n')
w('- A golden-log test is a command file with a stored log. HLC runs on the sources, and the new log is compared with the stored one. It shows that HLC behaves as before, not that the behavior is right.')
w('- A C++ program (`test_*.cpp`) sits beside a command file and checks the messages and the model HLC gives. Its test cases pass, fail or are skipped.\n')
w('**Method**\n')
w('- The logs are compared as text, after davtests\' own scripts/log_compare.py has removed the order of messages and the run times. The stored logs were made on Linux.')
w('- "Same log" means identical text. "Same except Windows spelling" means the text differs only by backslashes in paths, `.exe` in program names, or empty lines in captured console output. A test "gives its stored log" when either is true.')
w('- The logs end with a coverage section that a Python module of the Linux build writes. The Windows release has no such module, so this section is left out.')
w('- The purpose of each of the %s tests written for HLC was read from its source, command file and log. The areas they are grouped in are an interpretation. The purposes of the suites come from their own files and folder names.' % n(O['tests']))
w('- For the skipped cases, the skips were switched off in a copy of the C++ programs, by davtests\' scripts/unskip.py and for 13 cases by hand, and the copy was built and run.')
w('- The list of all %s tests with one line on each, tests-outside-reports.csv, comes with the data of this report.\n' % n(OUT['tests']))

# ---------------------------------------------------------------- 1
w('## 1. Summary: what the chapter reports leave out\n')
small = [('Google/generic', 'Short snippets of basic constructs, most without the declarations around them'),
         ('Google/generated', 'The assignment operators (11.4.1), and one file that holds only a comment'),
         ('Google/testbenches', 'UVM testbenches with agents, drivers, monitors, scoreboards and sequences'),
         ('Google/sanity', 'Shows that HLC reports a deliberate syntax error'),
         ('Chapter test without a C++ program', '24.7--program_exit_outside_program: calls `$exit` outside a program block')]
line = lambda name, d, why: [name, d['tests'], d['with_cpp'], repro(d), res(d, DIFF), res(d, NOT), why]
table(['Group', 'Tests', 'With a C++ program', 'Give their stored log', 'Different log', 'Not run', 'What it is for'],
      [line('Suites of other projects (section 2)', S, 'Test suites, cell libraries and designs of other open-source projects: broad SystemVerilog and Verilog code'),
       line('Tests written for HLC (section 3)', O, 'One feature, message or option each, and complete designs')]
      + [line('%s (section 4)' % g if g.startswith('Google') else '%s (section 4)' % g, G[g], why) for g, why in small]
      + [line('Total', OUT, 'Everything outside the chapter reports')])
w('One more C++ program, hlc/CmdArgs/test_CmdArgs.cpp, belongs to no single command file: its %d cases run HLC with wrong command-line arguments and check the messages.\n' % cmd['PASS'])

# ---------------------------------------------------------------- 2
w('## 2. Suites of other projects\n')
w('These %s tests keep a check on real code that nobody wrote with HLC in mind. Most have only a stored log; %d have a C++ program.\n' % (n(S['tests']), S['with_cpp']))
ABOUT = {
    'Verilator': 'Tests of the Verilator simulator: wide language coverage, including code it must reject (names that contain _bad)',
    'Icarus': 'Tests of the Icarus Verilog simulator: its main collection, tests with user-defined system tasks (vpi) and contributed tests',
    'YosysTests': 'The separate test collection of the Yosys synthesis tool: regressions, architectures, back ends and front ends',
    'UtdSV': 'Verilog files of the utd-SystemVerilog parser project, most of them modules of a processor compiled one by one',
    'YosysTestSuite': 'The tests in the Yosys source tree, one test per source file, all with the same options',
    'Yosys': 'A smaller set of the same Yosys tests: %d of its %d tests have the same source as a YosysTestSuite test',
    'XilinxUnisimLibrary': 'Models of the cells of Xilinx FPGAs, one test per cell',
    'Sky130Cell': 'Models of the standard cells of the SkyWater 130 nm chip process, one test per cell',
    'Zachjs': 'Tests of sv2v, a converter from SystemVerilog to Verilog',
    'Sky130Udp': 'The user-defined primitives of the SkyWater 130 nm process',
    'YosysOldTests': 'Larger designs used as tests for Yosys, such as an AES core and openMSP430',
    'YosysBigSim': 'Larger designs Yosys simulates after synthesis, such as an ARM and an MSP430 processor',
    'black-parrot-2024': 'The BlackParrot 64-bit RISC-V multicore processor, version of 2024, in six configurations'}
def share(a, b):
    return sum(1 for g in DUPES['groups'] if any(x.startswith(a) for x in g) and any(x.startswith(b) for x in g) for x in g if x.startswith(a))


ABOUT['Yosys'] %= (share('Yosys/', 'YosysTestSuite/'), G['Yosys']['tests'])
tests_of = collections.defaultdict(list)
for r in ROWS:
    tests_of[r['group']].append(r['test'])
nerr = {g: errors(tests_of[g]) for g in G}
table(['Suite', 'Tests', 'With a C++ program', 'Cases passed', 'Cases skipped', 'Tests with an error message', 'What it is for'],
      [[s, G[s]['tests'], G[s]['with_cpp'], G[s]['pass'], G[s]['skipped'], nerr[s], ABOUT[s]] for s in SUITES]
      + [['All suites', S['tests'], S['with_cpp'], S['pass'], S['skipped'], sum(nerr[s] for s in SUITES), '%s of the %s tests give their stored log' % (n(repro(S)), n(S['tests']))]])
w('**Folders of the larger suites.** The number after each folder is its count of tests.\n')
sub = REST['sub']
table(['Suite', 'Folders'], [[s, ', '.join('%s %d' % (k, v) for k, v in sorted(sub[s].items(), key=lambda x: -x[1]))] for s in ('Icarus', 'YosysTests', 'YosysTestSuite', 'Yosys', 'Zachjs', 'Sky130Cell')])

by = {s: collections.defaultdict(set) for s in SUITES}
ex = {}
for s in SUITES:
    for t in tests_of[s]:
        for m in LOGS[t]['msgs']:
            if m[0] in ERR:
                by[s][m[1]].add(t)
                ex.setdefault((s, m[1]), {})[t] = m[4]
bad = [t for t in tests_of['Verilator'] if '_bad' in base(t)]
bad_err = errors(bad)
VS = by['Verilator']['PA1510']
assert {t for t in SVR if t.startswith('Verilator/')} == VS and all(SVR[t]['as is']['syntax'] for t in VS)
assert not any(not x['sverilog']['syntax'] for t, x in SVR.items() if t not in VS)
asv = sorted(t for t in VS if not SVR[t]['sverilog']['syntax'])
bad_syn = [t for t in VS if t in bad and t not in asv]
rest_syn = len(VS) - len(asv) - len(bad_syn)
w('### What HLC reports on these suites\n')
w('A test with an error still passes when the stored log holds the same error. The errors are therefore known, and most have a cause in the source. '
  'The table names the most frequent kind of error of each suite. The message is one example of that kind; the count holds for the kind, so all tests with a syntax error count together, whatever its text.\n')
WHY = {
    'Verilator': 'HLC reads a `.v` file as Verilog. %d of the %d tests use SystemVerilog keywords, such as `final`, in a `.v` file; with the option -sverilog they get no syntax error. %d more have _bad in the name, for code Verilator must reject. The other %d hold text made for Verilator\'s own test scripts, such as lines with an error directive, C++ code or undefined macros, or forms the standard does not allow; three of them, t_hierarchy_identifier, t_preproc_kwd and t_preproc_def09, also show an error of HLC on legal code (see the next table).' % (len(asv), len(VS), len(bad_syn), rest_syn),
    'Icarus': 'All 22 are in the vpi folder: the C code that defines the system tasks is not part of the run.',
    'YosysTests': 'The source files of one test define the same module more than once.',
    'UtdSV': 'Each file is compiled alone, without the modules it instantiates.',
    'YosysTestSuite': 'Forms that only Yosys accepts, such as `module top(...);`, module names that start with $, a comma at the end of a port list or ~& between two operands; four testbenches with the undefined macro outfile; and files with deliberate syntax errors.',
    'Yosys': 'Files with deliberate syntax errors (folder errors).',
    'XilinxUnisimLibrary': 'In 47 of the tests the cell uses an internal module of the vendor that the library folder does not hold. In the other 10, such as MMCME2_BASE, it uses another cell of the library, which the test does not compile.',
    'Sky130Cell': 'The file sets `default_nettype none` and connects an output declared without a net type to a gate. In a small repro, the same module without the directive gets no message.',
    'Zachjs': 'The tests by folder: ' + ', '.join('%s %d' % x for x in collections.Counter(t.split('/')[1] for t in by['Zachjs']['PA1510']).most_common()).replace('lex', 'lex (macros and lexer)') + '. The 5 tests of folder lex hold legal code that HLC rejects (see the next table); macro_sv has a second error, about mixed quotes. Of the others, two use a macro that the file does not define, three mix plain quotes with the special macro quotes of 22.5.1 in a way the standard reads differently, and one declares ports in a module without a port list.',
    'Sky130Udp': 'The primitive lists its output last; the standard wants the output first (29.3.1).',
    'black-parrot-2024': 'HLC is wrong: the module declares these ports (see the next table). The other errors are 5 modules that exist in the folder but are not in the file list, such as `bsg_clkgate_optional`, and 2 module names that the sources misspell, `bsg_lru_psuedo_tree_encode` and `bsg_array_cocentrate_static`.'}
rows = []
for s in SUITES:
    if not by[s]:
        rows.append([s, 0, 'none', 0, 'No test of this suite gets an error.'])
        continue
    c, ts = max(by[s].items(), key=lambda x: (len(x[1]), x[0]))
    if s == 'black-parrot-2024':
        c, ts = 'CP3202', by[s]['CP3202']
    t = sorted(ts, key=lambda t: (len(ex[(s, c)][t]), t))[0]
    rows.append([s, nerr[s], msg(cut(ex[(s, c)][t].split('\n')[0], 110)), len(ts), WHY[s]])
table(['Suite', 'Tests with an error', 'Most frequent kind of error, one message', 'Tests with this kind of error', 'Cause'], rows)
w('Of the %d Verilator tests with _bad in the name, %d get an error from HLC. Whether the other %d break a rule of the standard was not checked.\n' % (len(bad), bad_err, len(bad) - bad_err))
w('**Errors on legal code.** Six kinds of errors turned out to be wrong. The chapter reports have only a part of the last one. Each was shown again with a small file that also holds a control case HLC handles well (r04 to r09 in the data of this report).\n')
KT = {}
for l in open(V / 'repro/r06_keyword_versions/tables.txt', encoding='utf-8').read().split('\n')[1:]:
    if l:
        x = re.match(r'(\S+)\s+(\S+)\s+(\d+) of (\d+)\s+(\d+) of (\d+)\s+(.*)', l).groups()
        KT[x[0], x[1]] = tuple(map(int, x[2:6])) + (x[6],)
a95, a05, b05, b09 = KT['1364-1995', '1364-2001'], KT['1364-2005', '1800-2005'], KT['1364-1995', '1800-2005'], KT['1800-2005', '1800-2009']
assert a05 == b05 == KT['1364-2001', '1800-2005'] and b09[0] == b09[1] and a95[4] == 'incdir' and 'logic' in a05[4].split(), KT
KW = ('Under "1364-1995" these are %d of the %d keywords that came with 1364-2001; under each of the three 1364 versions, %d of the %d that came with 1800-2005; under "1800-2005", all %d that came with 1800-2009. '
      'A few words, such as `logic` and `bit`, do become free, but only when no later `begin_keywords` of the same file names a newer version' % (a95[0], a95[1], a05[0], a05[1], b09[0]))
assert sum(m[1] == 'PP1253' and 'WITH_C_' in m[4] for m in LOGS['IbexGoogle/IbexGoogle']['msgs']) == 20
mac = sorted(t for t, v in LOGS.items() if any(m[1] == 'CP3202' and 'bsg_launch_sync_sync' in m[2] for m in v['msgs']))
one = {len([m for m in LOGS[t]['msgs'] if m[1] == 'CP3202']) for t in mac}
assert len(mac) == 9 and one == {84}
table(['Clause', 'What HLC does', 'What the standard says', 'Message', 'Tests'], [
    ['23.3.2.3, 23.3.2.4', 'Rejects a port connection without a signal name, such as `.clk` or `.*`, when it comes from a macro that is defined above the declaration of the signal: above the module, or in the module before the declaration. A macro defined after the declaration is accepted. HLC looks for the signal above the macro text, not above the place where the macro is used (interpretation). The chapter 22 report has the wrong positions (BUG-4), but not this error.',
     'The port connects to the signal of the same name in the module that holds the instance.', '`[ERR:CP3202] Port "iclk_i" is connected by name but nothing of that name is declared before the instance`', 'All 6 black-parrot-2024 tests and the 3 black-parrot tests, 84 messages each'],
    ['5.6.1', 'Rejects an escaped identifier, such as `\\abc`, that ends with a newline or a tab. One that ends with a space is accepted.', 'Escaped identifiers "end with white space", which includes tabs and newlines (5.3).',
     '`[SNT:PA1510] Syntax error: mismatched input`, at the backslash', 'Verilator/t_hierarchy_identifier'],
    ['22.5.1', 'Rejects a macro use with a newline between the macro name and the left parenthesis of its arguments. A space or a tab is accepted.', '"White space shall be allowed between the text macro name and the left parenthesis in the macro usage."',
     '`[ERR:PP1251] Macro "FOO" has arguments and must be used with parentheses`', 'Zachjs/lex/macro_whitespace_sv and Zachjs/lex/macro_whitespace_v'],
    ['22.5.1', 'Replaces a macro argument also inside the name of a system task: with the argument `display` in the macro text `$display(display);` and the actual argument "a", it reads `$"a"("a");` (interpretation).',
     'A name after $ is the name of a system task or function (5.6.3), so the word is not an argument there.', '`[SNT:PA1510] Syntax error: no viable alternative at input \'$"display"\'`', 'Zachjs/lex/macro_sv, Zachjs/lex/macro_iv_sv and Zachjs/lex/macro_iv_v'],
    ['22.5.1', 'Loses the default of a macro argument that is empty, such as `b=`, or a pair of parentheses, `b=()`, unless it is the first argument. A use without this argument is then an error.', 'The default text may be "explicitly specified to be empty by adding an = token after the formal argument name".',
     '`[ERR:PP1253] Missing argument "4 (WITH_C_)" in the use of macro "DV_CHECK_FATAL"`', 'IbexGoogle, 20 messages, and Verilator/t_preproc_def09'],
    ['22.14', 'Still reserves most of the newer keywords in a block of an older version. %s. The chapter 22 report has the other side of this for one word: `interface` still works as a keyword under "1364-2005" (BUG-11).' % KW,
     '"only the identifiers listed as reserved keywords in the specified version are considered to be reserved words"',
     '`[SNT:PA1511] "bit" is a reserved keyword and cannot be used as a name`', 'Verilator/t_preproc_kwd, in the blocks of 1364-1995, 1364-2001, 1364-2005 and 1800-2005']])
w('**White space.** HLC accepts a form feed nowhere, although the standard counts it as white space (5.3). No source file of the suites holds one, so no test shows it (r10 in the data of this report). The chapter 5 report lists it as not tested.\n')
w('**Verilator tests that need -sverilog.** These %d tests get no syntax error when the option is added to their command files: %s.\n' % (len(asv), ', '.join(base(t) for t in asv)))

# ---------------------------------------------------------------- 3
w('## 3. Tests written for HLC\n')
kinds = collections.Counter(ROW[t]['kind'] for g in OWN for t in tests_of[g])
d = 'area: Complete designs and verification libraries'
w('Of the %d tests, %d check a language feature, %d deal with illegal code or an error message, %d with an option of HLC or a file problem, and %d compile a complete design. %d have a C++ program, with %s cases passed and %d skipped. '
  'The table lists the tests by area and by family. The %d whole designs and testbenches of its last row have a table of their own below.\n'
  % (O['tests'], kinds['feature'], kinds['error'], kinds['option'], kinds['design'], O['with_cpp'], n(O['pass']), O['skipped'], G[d]['tests']))
EX = {
    'CmdArgs': ['CacheNotCreatable', 'DashFMissing', 'TimescaleEmpty'],
    'ErrorCatalog': ['13--error_rules', '29--error_rules', '5--error_rules'],
    'NetsAndVariables': ['Implicit', 'MissingArgument', 'Program'],
    'Sequence': ['sequence11', 'sequence17', 'sequence22'],
    'area: Parameters': ['LoopParam', 'PackageTypeParam', 'ParamScope'],
    'area: Expressions, operators, constants and selects': ['ConstCapital', 'BitSelectPartSelectInFunction', 'StreamingOp'],
    'area: Tasks, functions and system calls': ['FuncArgsByName', 'DpiChandle', 'BuiltinSystemTF'],
    'area: Types, structures, enums, nets and arrays': ['EnumConst', 'StructStructHierPath', 'TypedefUnpacked'],
    'area: Hierarchy, instances, binding and ports': ['BlackboxMissingDef', 'HighConnPart', 'MultiPort'],
    'area: Generate blocks': ['GenScopeFunc', 'DoubleLoop', 'GenerateModule'],
    'area: Packages, imports and compilation units': ['PackageOrder', 'CrossFileDefinitionsNoFileUnit', 'PkgImportPkg'],
    'area: Procedural code and control flow': ['ForeachForeach', 'CaseFullElab', 'ProcForLoop'],
    'area: Preprocessor and compiler directives': ['1364_2005', 'PreProcMacro', 'PreprocLine'],
    'area: Classes, constraints, randomization and coverage': ['ClassMini', 'CovergroupDecl', 'ClassMemberFunc'],
    'area: Assertions, sequences, checkers and clocking': ['CheckerDecl', 'ClockingDrive', 'ExpectStmt'],
    'area: Command line, files and libraries': ['DashYTest', 'ParamFileNoTop', 'FileListWithCompressed'],
    'area: Interfaces and modports': ['InterfacePortRules', 'InterfaceIdentifiers', 'ModportIODecl'],
    'area: Gates, UDPs and specify blocks': ['Gates', 'SpecifyBlock', 'Udp']}
FAMILY = {'CmdArgs': 'Family CmdArgs: wrong or missing command-line arguments and files', 'ErrorCatalog': 'Family ErrorCatalog: one file of illegal code per chapter of the standard (3 to 35), and built-in methods',
          'NetsAndVariables': 'Family NetsAndVariables: net or variable kind of every declaration and port, and default_nettype', 'Sequence': 'Family Sequence: operators of sequence expressions'}
rows = []
order = sorted((g for g in OWN if 'Complete' not in g), key=lambda g: (g in FAMILY, -G[g]['tests']))
for g in order:
    e = []
    for x in EX[g]:
        t = [t for t in tests_of[g] if base(t) == x][0]
        why = ROW[t]['purpose']
        e.append('%s: %s' % (x, why if why[:2].isupper() else why[0].lower() + why[1:]))
    k = collections.Counter(ROW[t]['kind'] for t in tests_of[g])
    rows.append([FAMILY.get(g, g.replace('area: ', '')), G[g]['tests'], G[g]['with_cpp'], G[g]['pass'], G[g]['skipped'],
                 ', '.join('%s %d' % (a, b) for a, b in k.most_common()), '; '.join(e)])
rows.append(['Complete designs and verification libraries', G[d]['tests'], G[d]['with_cpp'], G[d]['pass'], G[d]['skipped'],
             ', '.join('%s %d' % x for x in collections.Counter(ROW[t]['kind'] for t in tests_of[d]).most_common()), 'See the next table'])
for i, k in enumerate(('tests', 'with_cpp', 'pass', 'skipped')):
    assert sum(r[i + 1] for r in rows) == O[k], k
table(['Area or family', 'Tests', 'With a C++ program', 'Cases passed', 'Cases skipped', 'Kinds', 'Three examples'], rows)
w('### Complete designs and verification libraries\n')
LIB = re.compile(r'(^|/)(1800\.2-2017-1\.0|uvm-1\.2|uvmc-2\.2|ovm-2\.1\.2|vmm-1\.1\.1a)/')
MISS = {'CP3030', 'CP3032', 'CP3033', 'CP3036', 'CP3039', 'CP3202', 'PP1214', 'PP1250', 'PP1253'}
why = collections.defaultdict(list)
for t in tests_of[d]:
    e = [m for m in LOGS.get(t, {'msgs': []})['msgs'] if m[0] in ERR]
    half = lambda f: 2 * sum(bool(f(m)) for m in e) > len(e)
    if e:
        why['fatal' if all(m[0] == 'FTL' for m in e) else 'macro' if t in mac else 'library' if half(lambda m: LIB.search(m[2])) else 'model' if half(lambda m: m[1].startswith('DV'))
            else 'missing' if half(lambda m: m[1] in MISS) else 'other'].append(base(t))
assert sum(len(x) for x in why.values()) == nerr[d] and why['fatal'] == ['Earlgrey_nexysvideo'] and len(why['macro']) == 3, why
w('%d tests compile whole designs and testbenches, and %d of them get error messages. The column Errors counts the error and syntax error messages. Each test counts once in this list, under the source of most of its messages:\n' % (G[d]['tests'], nerr[d] - 1))
w('- In %d tests from the files of a verification library: UVM, OVM or VMM (section 9 for UVM).' % len(why['library']))
w('- In %d tests from names, modules, macros or include files that are not part of the run.' % len(why['missing']))
w('- In %d tests from HLC\'s check of the model it builds, with messages such as `Design model reference ... is not bound`: %s. The four cva6 tests among them also miss 5 modules.' % (len(why['model']), ', '.join(sorted(why['model'], key=str.lower))))
w('- In the 3 tests of black-parrot from the wrong error on ports in macros (section 2).')
w('- In %d tests from other rules, such as a module that is defined more than once: %s.\n' % (len(why['other']), ', '.join(sorted(why['other'], key=str.lower))))
w('Earlgrey_nexysvideo gets only fatal messages: HLC says that 394 source files do not exist, although they are in tests/Earlgrey_nexysvideo. They lie outside the folders that the command file names with -wd, so HLC compiles none of them. '
  'With the parent folder added as a -wd folder, HLC finds such files.\n')
print({k: v for k, v in why.items()})
RES = {SAME: 'same log', WIN: 'same except Windows spelling', DIFF: 'different log', NOT: 'not run'}
table(['Test', 'What it is', 'Errors', 'Stored log'], [[t.split('/')[0] if t.split('/')[0] == base(t) else t, ROW[t]['purpose'],
                                                     '-' if ROW[t]['result'] == NOT else '0 (400 fatal)' if ROW[t]['fatal'] == 400 else ROW[t]['error'] + ROW[t]['syntax'] + ROW[t]['fatal'], RES[ROW[t]['result']]]
                                                    for t in sorted(tests_of[d], key=str.lower)])

# ---------------------------------------------------------------- 4
w('## 4. Google tests that no chapter report counts\n')
gen = sub['Google/generic']
gg = sub['Google/generated']
table(['Group', 'Tests', 'With a C++ program', 'Cases passed', 'Cases skipped', 'Tests with an error message', 'What it is for'], [
    ['Google/generic', G['Google/generic']['tests'], G['Google/generic']['with_cpp'], G['Google/generic']['pass'], G['Google/generic']['skipped'], nerr['Google/generic'],
     'Snippets of basic constructs, by folder: ' + ', '.join('%s %d' % (k, v) for k, v in sorted(gen.items(), key=lambda x: -x[1])) + '. Most errors come from names that a snippet uses but does not declare.'],
    ['Google/generated', G['Google/generated']['tests'], G['Google/generated']['with_cpp'], G['Google/generated']['pass'], G['Google/generated']['skipped'], nerr['Google/generated'],
     'Generated files: ' + ', '.join('%s %d' % (k, v) for k, v in sorted(gg.items(), key=lambda x: -x[1])) + '. The skipped cases of assignment_op need a simulation. The file of swerv holds only a comment, so no design is compiled.'],
    ['Google/testbenches', G['Google/testbenches']['tests'], G['Google/testbenches']['with_cpp'], G['Google/testbenches']['pass'], G['Google/testbenches']['skipped'], nerr['Google/testbenches'],
     'UVM testbenches for one feature or a few together: agent, driver, monitor, scoreboard, sequence, run_test, or a read of the resource database. All errors are in the files of the UVM library (section 9).'],
    ['Google/sanity', 1, 0, 0, 0, nerr['Google/sanity'], 'A file with a deliberate syntax error, to show that HLC reports it'],
    ['24.7--program_exit_outside_program', 1, 0, 0, 0, nerr['Chapter test without a C++ program'], 'A `$exit` call outside a program block (24.7); the other chapter 24 tests have a C++ program now']])

# ---------------------------------------------------------------- 5
w('## 5. Tests that repeat another test\n')
w('%d groups of tests, %d tests in all, compile exactly the same source files. In %d of the groups, %d tests, the options are the same too, so these tests add nothing to each other except their stored log.\n'
  % (len(DUPES['groups']), sum(len(g) for g in DUPES['groups']), len(DUPES['exact']), sum(len(g) for g in DUPES['exact'])))
ys, udp = share('Yosys/', 'YosysTestSuite/'), share('Sky130Udp/', 'Sky130Cell/')
partner = share('YosysTestSuite/', 'Yosys/') + share('Sky130Cell/', 'Sky130Udp/')
yt = sum(len([x for x in g if x.startswith('YosysTests/')]) for g in DUPES['exact'] if sum(x.startswith('YosysTests/') for x in g) > 1)
few = [sum(len(g) for g in DUPES['groups'] if {x.split('/')[0] for x in g} == {f}) for f in ('CmdArgs', 'ParamLine')]
left = sum(len(g) for g in DUPES['groups']) - ys - udp - yt - sum(few)
assert left - partner == 56, (left, partner)
table(['Tests', 'What they repeat'], [
    ['%d of the %d Yosys tests' % (ys, G['Yosys']['tests']), 'The same source as a YosysTestSuite test'],
    ['%d of the %d Sky130Udp tests' % (udp, G['Sky130Udp']['tests']), 'The same source as a test of Sky130Cell/models'],
    ['%d of the %d YosysTests tests' % (yt, G['YosysTests']['tests']), 'The same files and options as at least one other YosysTests test: the tests differ only in the Yosys script, which HLC does not read'],
    ['%d CmdArgs and %d ParamLine tests' % tuple(few), 'The same small file as other tests of their family, with other options: that is their purpose'],
    ['The other %d tests' % left, '%d are the YosysTestSuite and Sky130Cell tests that the Yosys and Sky130Udp tests above repeat. The other %d are pairs and small groups in Verilator, Icarus, YosysTestSuite and the tests written for HLC.' % (partner, left - partner)]])

# ---------------------------------------------------------------- 6
w('## 6. Known gaps: the skipped cases\n')
conf = [s for s in GAPS if s['now'] == 'FAIL']
w('A skipped case names something HLC does not do yet, or something only a simulator can show. The %d skipped cases outside the chapters are in %d programs. '
  '%d need a simulation, %d are not gaps on a second look, and %d are known gaps.\n' % (len(SKIPS), len({s['program'] for s in SKIPS}), len(SIM), len(NG), len(GAPS)))
w('**Are the skips still needed?** The cases were run once more with their skips switched off. %d cases pass now, so their skips can be removed.\n' % NOW['PASS'])
NC = {k: collections.Counter(s['now'] for s in x) for k, x in (('gap', GAPS), ('ng', NG), ('sim', SIM))}
table(['Result with the skip off', 'Known gaps', 'Not a gap', 'Need a simulation', 'All'],
      [[label, NC['gap'][k], NC['ng'][k], NC['sim'][k], NOW[k]] for label, k in (('Fails', 'FAIL'), ('Passes', 'PASS'), ('The skip stands under a condition, which still holds', 'CONDITION'), ('Nothing is checked behind the skip', 'NO CHECK'))]
      + [['All', len(GAPS), len(NG), len(SIM), len(SKIPS)]])
w('### Known gaps by kind\n')
TH = {
    'Rule violation not reported': 'accepts code that the standard forbids',
    'Property, type or link missing or wrong in the model': 'leaves a property out of its model or gives it a wrong value',
    'Implicit nets': 'does not create or list the net that an undeclared name in a port connection or assignment declares (6.10)',
    'Generate blocks: selection and names': 'does not choose between generate branches, or gives the blocks no name (27)',
    'Needs elaboration or evaluation': 'leaves a value or a link that only elaboration gives',
    'False error on legal code': 'reports an error for legal code',
    'Preprocessor and time units': 'misses rules on time units (3.14) and directives',
    'Undeclared name or type not reported as an error': 'gives no error for a name that is declared nowhere',
    'Library maps and configurations': 'does not apply parts of clause 33'}
c1, c2, c3 = (collections.Counter(s['theme'] for s in x) for x in (GAPS, conf, FREE))
assert set(c1) == set(TH), set(c1) ^ set(TH)
table(['Kind of gap', 'Cases', 'Fail with the skip off', 'In no chapter report', 'What HLC does'], [[t, k, c2[t], c3[t], 'HLC ' + TH[t]] for t, k in c1.most_common()]
      + [['All known gaps', len(GAPS), len(conf), len(FREE), 'See the next table for those in no chapter report']])
w('### Gaps that no chapter report mentions\n')
w('The matching of gaps with the chapter reports was done by reading (interpretation). A row marked "no explicit sentence" is about a rule that the standard implies but does not state.\n')
NOWT = {'FAIL': 'fails', 'PASS': 'passes', 'CONDITION': 'condition still holds', 'NO CHECK': 'nothing checked'}
key = lambda c: [int(x) if x.isdigit() else 0 for x in re.findall(r'\d+', c)] or [999]
gr = collections.OrderedDict()
for s in sorted(FREE, key=lambda s: (key(s['clause']), s['gap'])):
    gr.setdefault((s['clause'], s['gap']), []).append(s)
rows = []
for (cl, gap), ss in gr.items():
    assert len({bool(s.get('implied')) for s in ss}) == 1, gap
    rows.append([cl, gap[0].upper() + gap[1:] + (' (no explicit sentence)' if ss[0].get('implied') else ''), ', '.join(dict.fromkeys(base(s['test']) for s in ss)), len(ss),
                 ', '.join(NOWT[k] for k in dict.fromkeys(s['now'] for s in ss))])
table(['Clause', 'What HLC does', 'Tests', 'Skipped cases', 'With the skip off'], rows)
w('The two cases for clause 26.3 are exceptions to a row that the chapter 26 report marks Supported.\n')
w('### Skips to look at again\n')
stale = sorted((s for s in NG if s.get('look')), key=lambda s: (s['now'] != 'PASS', s['test'].lower()))
free8 = [s for s in stale if s['now'] == 'PASS']
assert len(free8) == NOW['PASS'] == 8
w('In these %d cases the reason given for the skip, or the check itself, does not fit what HLC does. The skips of the first %d can be removed now, because the cases pass. The others need a new check.\n' % (len(stale), len(free8)))
table(['Test', 'Case', 'What HLC does', 'With the skip off'], [[base(s['test']), s['case'], s['gap'][0].upper() + s['gap'][1:], NOWT[s['now']]] for s in stale])
w('Four of the known gaps differ from a chapter 23 row marked Supported: the row tests another form of the rule.\n')
table(['Tests', 'What HLC does', 'What the chapter 23 report covers'], [
    ['pmux2shiftx.v (Yosys), pmux2shiftx (YosysTestSuite)', 'Reports nothing for a name declared twice in one ANSI list, `input [9:0] A, B, C, D, D`', 'A repeated explicit port name `.p`, and a repeated name in a non-ANSI port list (23.2.2.1, 23.2.2.2). The chapter 25 report has this defect (BUG-13).'],
    ['map_cmp.v, opt_expr_cmp.v (Yosys)', 'Reports the port as missing from the port list, but not its illegal initial value, for `output o1_1 = 4\'b0000 > a;` in a non-ANSI module', 'An initial value on an ANSI output net port (23.2.2.2)']])

# ---------------------------------------------------------------- 7
w('## 7. Test infrastructure\n')
w('These files run, compare or measure the tests; they are not tests themselves.\n')
table(['File', 'What it is for'], [
    ['scripts/regression.py', 'Runs HLC and its database reduction tool on every command file, several at once, and compares the statistics of each log with the stored one. Its result PASS does not mean identical text.'],
    ['scripts/log_compare.py, scripts/log_parser.py', 'Remove run-to-run noise from a log; split a log into its messages'],
    ['scripts/reducer.py', 'Runs the database reduction tool alone on the results of a regression'],
    ['scripts/coverage.py', 'Writes the coverage section of the logs: the share of the source text of a design, without comments and reserved keywords, that the HLDB model accounts for. Needs the Python module of HLDB.'],
    ['scripts/summarize.py', 'Reads the result files of a regression on the build servers and collects its errors, warnings, statistics and reduction results in summary files'],
    ['scripts/event_coverage.py', 'Reports which HLC messages the logs hold and which of them a C++ program checks'],
    ['scripts/pr_event_check.py', 'Checks every message of a regression run against the C++ program of its test'],
    ['scripts/unskip.py', 'Finds the `GTEST_SKIP()` calls that are no longer needed'],
    ['scripts/shard_tests.py, collect_modified.py, extract.py, extract_all.py, ci_context.py', 'Helpers for the build servers: split the programs over machines, collect the changed logs, unpack the results, record the run'],
    ['scripts/check_ast_staged.py', 'Reports staged files with changes inside AST debug blocks'],
    ['scripts/utils.py', 'Functions the other scripts share'],
    ['scripts/blacklisted.py', 'The tests that are never run: SimpleParserTest/SimpleParserTestCache and wav-lpddr-hw/verif/run/Lpddr'],
    ['scripts/filter.lst', 'A list of 42 tests for a shortened run by hand. The workflows for pull requests and for unneeded skips write their own list over it.'],
    ['scripts/valgrind.lst', 'The 50 large designs of the memory check'],
    ['scripts/event_blacklist.txt, ignored_events.txt', 'Tests, source files and messages that the message report leaves out'],
    ['scripts/reserved_keywords.txt', 'The 248 reserved keywords that coverage.py removes from the source text'],
    ['.github/workflows/pr.yml', 'Runs on each pull request: the tests of the changed files'],
    ['.github/workflows/hlc.yml', 'Started by hand: the full regression, all C++ programs, and a summary with the message report'],
    ['.github/workflows/valgrind.yml, unskip.yml', 'Started by hand: the memory check, and a pull request that removes unneeded skips'],
    ['.github/workflows/coverage-pages.yml, docs/coverage', 'The chapter reports, their repros, and the workflow that publishes them as web pages'],
    ['docs/coverage/tools', 'covsite.py builds and checks the web pages, repros.py runs the repros again, new_tests.py lists the tests added since a report, update_events.py updates the quoted messages, draft_issues.py drafts issues from the findings'],
    ['CMakeLists.txt, include/davtests, third_party/googletest', 'Build one program from each `test_*.cpp`; the shared header; the C++ test framework'],
    ['.claude', 'Guides for writing tests, the list of skipped tests, an overview of HLC and HLDB, and the skill that writes the chapter reports'],
    ['requirements.txt, scripts/scripts.pyproj, scripts/scripts.sln, .clang-format, .clang-tidy, .gitmodules', 'The Python packages of the scripts, a Visual Studio project for them, the format and check rules for C++ files, and the link to the C++ test framework'],
    ['third_party/UVM', 'Verification libraries. The tests compile UVM 1800.2-2017 1.0, UVM 1.2, OVM 2.1.2, VMM 1.1.1a, SVAUnit and SVUnit; no test uses UVM 1.1d or the second folder of SVAUnit (section 8).']])

# ---------------------------------------------------------------- 8
tops = FILES['tops']
tf, sv, used, svu = (sum(v[k] for v in tops.values()) for k in ('files', 'sv', 'used', 'sv_used'))
w('## 8. Source files no test uses\n')
w('tests and third_party/UVM hold %s files, %s of them SystemVerilog or Verilog. HLC reads %s of the %s when all tests run; %s are never read. Most of the unread files belong to imported projects that are only partly compiled.\n'
  % (n(tf), n(sv), n(svu), n(sv), n(sv - svu)))
w('**Folders of which no test reads a single file**\n')
Z = {'third_party/UVM/uvm-1.1d': 'UVM 1.1d; the tests use UVM 1.2 or 1800.2-2017',
     'tests/Earlgrey_nexysvideo': 'An FPGA design. Its test names the files outside its working folder, so HLC reports them as missing (section 3).',
     'tests/wav-lpddr-hw': 'An LPDDR memory interface project. Its only test starts a shell script and is never run.',
     'third_party/UVM/svaunit_cp': 'A second folder of SVAUnit; the tests use third_party/UVM/svaunit',
     'tests/MiniAmiq': 'A UVM example. Its command file compiles only the UVM and SVAUnit packages, none of the files here.', 'tests/BlackParrotExpon': 'One module, `vcache_profiler`; no command file names it',
     'tests/BuildOVMPkg': 'One old command-line file; the test of this name compiles only the OVM package',
     'tests/TestInstall': 'A CMake project and a Makefile for a small program whose source is not in davtests, so it cannot be built here'}
allz = {k for k, v in tops.items() if not v['used'] and '/' in k and not k.endswith('README')}
assert allz == set(Z), allz ^ set(Z)
table(['Folder', 'SystemVerilog files', 'What it is'], [[k, tops[k]['sv'], Z[k]] for k in Z])
w('**Partly used projects.** The table lists every folder with 20 or more unread SystemVerilog files.\n')
part = sorted(((k, v) for k, v in tops.items() if v['sv'] - v['sv_used'] >= 20 and v['used']), key=lambda x: x[1]['sv_used'] - x[1]['sv'])
table(['Folder', 'SystemVerilog files', 'Read by a test', 'Never read'], [[k, v['sv'], v['sv_used'], v['sv'] - v['sv_used']] for k, v in part])
w('The C and C++ files under tests belong to the imported testbenches, and no test compiles them. The exception is 14 files with the ending .h, such as tests/UtdSV/sys.h: they hold Verilog code that tests read with an include directive. They are not among the %s SystemVerilog files.\n' % n(sv))

# ---------------------------------------------------------------- 9
w('## 9. Results\n')
w('### Golden logs\n')
table(['Result', 'Outside the chapter reports', 'Chapter tests', 'All tests'],
      [[a, res(OUT, k), res(CH, k), res(ALL, k)] for a, k in (('Same log', SAME), ('Same except Windows spelling', WIN), ('Different log', DIFF), ('Not run', NOT))]
      + [['All', OUT['tests'], CH['tests'], ALL['tests']]])
w('davtests\' own regression.py reports PASS for every test that ran, except the two that end with a stack overflow, because it compares only statistics. The three tests with a different log:\n')
table(['Test', 'What differs'], [
    ['Verilator/t_if_deep', 'HLC on Windows stops with exit code 0xC00000FD, a stack overflow, on a chain of nested if statements. The stored Linux log shows a normal end.'],
    ['Verilator/t_math_cond_huge', 'HLC on Windows stops with exit code 0xC00000FD, a stack overflow, on a chain of nested `?:` operators. The stored Linux log shows a normal end.'],
    ['FileListWithCompressed', 'The command file names a compressed file, dut.sv.gz. HLC reads its bytes as text on both systems and gives the same syntax error, but prints another syntax tree.']])
w('**How deep is too deep?** In a small repro, HLC on Windows compiles up to 133 nested `?:` operators or if statements and overflows at 134. An else-if chain works up to 134 and overflows at 135, or at 134 when the syntax tree is printed. '
  'Of the %s tests that ran, only t_if_deep and t_math_cond_huge overflow the stack.\n' % n(ALL['tests'] - res(ALL, NOT)))
EXIT = {'0': 'No error', '4': 'Errors', '3': 'Syntax errors only', '7': 'Syntax errors and other errors', '1': 'A fatal error, or an error before compilation', '3221225725': 'Stack overflow'}
xa = collections.Counter(r['exit'] for r in ROWS)
assert set(xa) - {'', None} <= set(EXIT), xa
print('exit', xa)
assert sum(xa[k] for k in EXIT) == ALL['tests'] - res(ALL, NOT)
w('**Exit codes.** The table counts all %s tests that ran, chapter tests included.\n' % n(ALL['tests'] - res(ALL, NOT)))
table(['Exit code of HLC', 'Meaning', 'Tests'], [['0xC00000FD' if k == '3221225725' else k, v, xa[k]] for k, v in EXIT.items()])
w('### C++ programs\n')
table(['Programs', 'Outside the chapter reports', 'Chapter tests', 'All'], [
    ['Programs built and run', cpp_out, CH['with_cpp'], INFO['programs']],
    ['Cases passed', pass_out, CH['pass'], INFO['pass']],
    ['Cases failed', 0, 0, INFO['fail']],
    ['Cases skipped', skip_out, CH['skipped'], INFO['skipped']]])
assert cpp_out + CH['with_cpp'] == INFO['programs'] and pass_out + CH['pass'] == INFO['pass'] and skip_out + CH['skipped'] == INFO['skipped']
w('### Errors in the UVM library\n')
in_lib = lambda t, lib: sum(1 for m in LOGS[t]['msgs'] if m[0] == 'ERR' and m[2].startswith(lib))
u17, u12 = ({t: k for t in LOGS for k in [in_lib(t, lib)] if k} for lib in ('1800.2-2017-1.0/', 'uvm-1.2/'))
assert not set(u17) & set(u12)
uv, chap = set(u17) | set(u12), lambda ts: sum(ROW[t]['group'] == 'chapter' for t in ts)
u = [t for t in LOGS if base(t) == 'uvm_agent_active'][0]
nu, par = in_lib(u, '1800.2-2017-1.0/'), sum(1 for m in LOGS[u]['msgs'] if m[0] == 'ERR' and m[1] == 'CP3382')
assert (nu, par) == (122, 102)
w('%d tests get errors in the files of a UVM library, %d of them chapter tests and %d outside the chapter reports. %d compile UVM 1800.2-2017 and %d compile UVM 1.2. %d of the %d tests with UVM 1800.2-2017 get exactly %d errors in the library.\n'
  % (len(uv), chap(uv), len(uv) - chap(uv), len(u17), len(u12), sum(k == nu for k in u17.values()), len(u17), nu))
w('%d of these %d errors are of one kind, such as `[ERR:CP3382] The call to "get_depth" requires parentheses`. The chapter 16 report has them as BUG-28: the code is legal. The other %d errors were not analysed there.\n' % (par, nu, nu - par))
w('### Which HLC messages the tests check\n')
c = EV['codes']
pct = lambda x: '%s (%.1f%%)' % (n(x), 100 * x / c['defined'])
lc = [x for x in EV['byCode'] if x['bucket'] == 'Not checked'] or [x for x in EV['byCode'] if 'not' in x['bucket'].lower() and x['localReports']]
print('buckets', collections.Counter(x['bucket'] for x in EV['byCode']))
w('scripts/event_coverage.py ran on the stored logs. It leaves out the 250 tests of scripts/event_blacklist.txt and the messages that davtests lists as ignored.\n')
table(['Measure', 'Codes'], [
    ['Message codes that davtests counts', n(c['defined'])],
    ['Seen in a log', pct(c['logged'])],
    ['Seen in a log and confirmed by a C++ program', pct(c['checked'])],
    ['Seen in a log, confirmed by no C++ program', pct(c['notChecked'])],
    ['Expected by a C++ program, seen in no log', pct(c['pending'])],
    ['Not seen anywhere', pct(c['dead'])]])
B = collections.defaultdict(list)
for x in EV['byCode']:
    B[x['bucket']].append('%s:%s %s' % (x['severity'], x['number'], x['name']))
have = sorted(k for k, v in EXC.items() if v['programs'] and v['bucket'] in ('Not checked', 'Dead') and v['logs'])
assert have == ['IllegalZeroValue', 'MultiplyDefinedMacro', 'NetOnlyKeyword', 'UnsupportedKeywordList'], have
B = {k: [x for x in v if x.split(' ')[1] not in have] for k, v in B.items()}
w('**Messages that still need a test.** Each has its severity, number and the name the C++ programs use. Four messages of the measure are not in this list, because a C++ program does look for them. For %s the program belongs to a left-out test. For IllegalZeroValue the program IllegalArraySize accepts this message or IllegalRange, which the measure does not count.\n' % ', '.join(x for x in have if x != 'IllegalZeroValue').replace(', UnsupportedKeywordList', ' and UnsupportedKeywordList'))
table(['Messages', 'Codes'], [
    ['Seen in a log, confirmed by no C++ program', ', '.join(sorted(B['Not checked']))],
    ['Expected by a C++ program, seen in no log', ', '.join(sorted(B['Pending']))],
    ['Not seen anywhere', ', '.join(sorted(B['Dead']))]])

# ---------------------------------------------------------------- 10
w('## 10. Chapter programs that no chapter report describes\n')
w('The chapter reports list the programs behind each requirement. %s of the %s chapter programs are named there, %d elsewhere in the report, and %d nowhere. '
  'All %d pass or skip their cases. 62 of them, all for clause 28, were added on Dec 20 2026, after the chapter reports. The other %d were already in the suite.\n'
  % (n(sum(v == 'requirement' for v in NAMED.values())), n(len(NAMED)), sum(v == 'elsewhere' for v in NAMED.values()), len(missing), len(missing), len(missing) - 62))
SIMS = {'11/11.10--string_bit_array-sim': 'a string stored in a bit array', '11/11.3.6--assign_in_exp-sim': 'an assignment inside an expression',
        '11/11.3.6--assign_in_expr-sim': 'an assignment inside an expression', '11/11.4.12.1--nested_repl_op-sim': 'nested replication operators',
        '11/11.4.12.1--repl_op-sim': 'the replication operator', '11/11.4.14.2--reorder_stream-sim': 'reordering of a generic stream',
        '11/11.4.14.2--reorder_stream_byte-sim': 'reordering of a generic stream by bytes', '11/11.4.2--unary_op_dec-sim': 'the -- operator',
        '11/11.4.2--unary_op_inc-sim': 'the ++ operator', '11/11.5.1--idx_neg_part_select-sim': 'an indexed part-select with -:',
        '11/11.5.1--idx_pos_part_select-sim': 'an indexed part-select with +:'}
KEEP = re.compile(r'(highz0|min:|tri|trireg|triand|wand|supply0|uwire|n?rn?mos|nmos|rcmos|tran|\$|randomize|vector-)')
up = lambda x: x if KEEP.match(x) else x[0].upper() + x[1:]
rows = []
for k in sorted(missing, key=lambda k: (key(k.split('/')[0]), k)):
    v = NOTN[k]
    e = v['error'] + v['syntax']
    assert ROW['Google/chapter-%s' % k]['fail'] == 0
    rows.append([k.split('/', 1)[1], up(SIMS.get(k, v['desc'])), v['pass'], v['skipped'], 'only in the UVM library' if e > 100 else e or 'none'])
table(['Program', 'What it tests', 'Cases passed', 'Cases skipped', 'Errors HLC reports'], rows)

# ---------------------------------------------------------------- 11
w('## 11. Changes since the report of Dec 22 2026\n')
w('That report used HLC built Dec 11 2026 and the suite of Dec 18 (commit 87f90e9f3); its C++ programs came from commit bd6dd7023.\n')
table(['Item', 'Dec 22 2026', 'Now', 'Why'], [
    ['Tests', '6,317', n(ALL['tests']), '185 new tests, 181 of them for clause 28, and 5 removed (four BlackBox tests and CmdArgs/SplitBad, for options HLC no longer has). Five more tests got a new name.'],
    ['Tests in no chapter report', '4,951', n(OUT['tests']), 'The chapter tests grew from 1,366 to %s: 181 new clause 28 tests, 71 clause 24 tests that have a C++ program now, and %d newer programs of other chapters' % (n(CH['tests']), CH['tests'] - 1366 - 181 - 71)],
    ['Tests outside the reports with a C++ program', '784', n(OUT['with_cpp']), 'New programs for Yosys, Zachjs, YosysTestSuite, Google/generic, YosysTests, Icarus and others'],
    ['Outside the reports, logs that differ', '88 with other messages, 1,515 with other text', '%d' % res(OUT, DIFF), 'The installed HLC now belongs to the suite; the old one was built before the logs were stored again'],
    ['C++ programs outside the reports that fail or do not build', '9 fail, 6 do not build', 'none', 'The installed HLC now belongs to the suite'],
    ['HLC messages confirmed by a C++ program', '258 of 283 (91.2%)', '%d of %d (%.1f%%)' % (c['checked'], c['defined'], 100 * c['checked'] / c['defined']), 'HLC defines 60 more messages'],
    ['Folders no test reads', '4', str(len(Z)), 'tests/MiniAmiq is new in the list. The old report missed tests/Earlgrey_nexysvideo, tests/wav-lpddr-hw and tests/BuildOVMPkg.']])
w('**Corrections to the old report**\n')
w('- It said that "Same log" meant equal text. It meant the PASS of regression.py, which compares only statistics. This report compares the full text.')
w('- It counted source files as read when an include directive named a file of the same name in another folder. This report uses the exact files HLC lists in its syntax trees.')
w('- It called Google/generated/swerv a processor design. The file of this test holds only a comment.')
w('- It called Google/sanity a minimal check that HLC runs. The test checks that HLC reports a deliberate syntax error.')
w('- It listed 72 clause 24 tests and 19 newer chapter programs here. All but one belong to the chapter tests now; section 10 lists the chapter programs that no report describes.\n')

# ---------------------------------------------------------------- 12
w('## 12. What is not checked, and open items\n')
w('**What this report does not check**\n')
w('- A stored log that is reproduced shows that HLC behaves as before, not that it follows the standard. %s of the %s tests have only a stored log.' % (n(OUT['tests'] - OUT['with_cpp']), n(OUT['tests'])))
w('- The errors HLC reports in the suites were sorted by message. Only the syntax errors of Verilator and Zachjs were looked at test by test, so more errors on legal code are possible.')
w('- The tests outside the chapters are not mapped to the requirements of the standard. The CSV file names the main clause of the tests written for HLC (interpretation).')
w('- HLC was not run on Linux for this report. The stored logs stand for its results there.\n')
w('**Open items**\n')
w('- Fix the stack overflow on Windows for deep nesting, or give HLC a larger stack there.')
w('- Correct the six kinds of errors on legal code and the form feed of section 2, and add them to the reports of chapters 5, 22 and 23.')
w('- Add -sverilog to the command files of the %d Verilator tests of section 2.' % len(asv))
w('- Let the command file of Earlgrey_nexysvideo name the parent folder with -wd, so that HLC finds its sources.')
w('- Remove the %d skips of section 6 whose cases pass now, and look again at the other %d skips whose reason does not fit.' % (len(free8), len(stale) - len(free8)))
w('- Add the %d gaps of section 6 to the reports of their chapters.' % len(FREE))
w('- Describe the %d programs of section 10 in the reports of chapters 11, 16, 18, 23, 25, 26 and 28.' % len(missing))
w('- Decide whether the repeated tests of section 5 are worth their run time.')
w('- Decide whether to keep the folders no test reads (section 8), and let MiniAmiq compile its own files.')
w('- Find out whether the other _bad tests of Verilator break a rule of the standard that HLC should report.')
text = '\n'.join(out).rstrip() + '\n'
bad_chars = sorted({c for c in text if ord(c) > 126})
assert not bad_chars, bad_chars
(HERE / 'other-tests.md').write_text(text, encoding='utf-8', newline='\n')
print(len(text), 'characters; gaps', len(GAPS), 'confirmed', len(conf), 'free', len(FREE), 'rows', len(gr), 'stale', len(stale))
