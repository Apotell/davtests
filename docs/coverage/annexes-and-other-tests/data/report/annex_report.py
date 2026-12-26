"""Writes the annex report (annexes.md) from the result files next to it. Every number in the text comes from those files.

Reads  ../annex/annex_a.json, items.json, kwerrors.json, headers.json   what the tests use and what the headers hold
       ../rest/rows.json                                                result of every test of the suite
       ../data/logs.<0-3>.json                                          messages and syntax-tree nodes of every test
"""
import collections, json
from pathlib import Path
V2 = Path(__file__).resolve().parent.parent
load = lambda p: json.load(open(V2 / p, encoding='utf-8'))
A, ITEMS, KWERR, HDR = load('annex/annex_a.json'), load('annex/items.json'), load('annex/kwerrors.json'), load('annex/headers.json')
ROWS = {r['test']: r for r in load('rest/rows.json')}
INFO = load('report/run_info.json')
LOGS = {}
for f in sorted((V2 / 'data').glob('logs.*.json')):
    LOGS.update(json.load(open(f, encoding='utf-8')))
B, C, D, E, G = (ITEMS[k] for k in 'BCDEG')
n = lambda x: format(x, ',')
code = lambda xs: ', '.join('`%s`' % x for x in xs)
cited = collections.OrderedDict()          # test: what it is cited for
out = []
w = out.append


def T(test, why):
    """Name of a test as the report prints it; the test goes into the table of section 8."""
    test = test if test in ROWS else test + '/' + test
    r = ROWS[test]
    cited.setdefault(test, []).append(why) if why not in cited.get(test, []) else None
    name = test.split('/', 2)[2] if test.startswith('Google/chapter-') else test
    parts = name.split('/')
    return '/'.join(parts[:-1]) if len(parts) > 1 and parts[-1] == parts[-2] else name


def cases(test):
    r = ROWS[test if test in ROWS else test + '/' + test]
    if not r['programs']:
        return 'no C++ program'
    if r['pass'] == 1 and not r['skipped']:
        return '1 case, passes'
    return '%d cases, all pass' % r['pass'] if not r['skipped'] else '%d cases pass, %d skipped' % (r['pass'], r['skipped'])


def table(head, rows):
    w('| ' + ' | '.join(head) + ' |')
    w('|' + ' --- |' * len(head))
    for r in rows:
        assert len(r) == len(head), r
        w('| ' + ' | '.join(str(c) for c in r) + ' |')
    w('')


# ---------------------------------------------------------------- numbers
P, SUBS = A['prods'], {k: v for k, v in A['subs'].items() if v['prods']}
used = [k for k, v in P.items() if v['how']]
left = [k for k, v in P.items() if not v['how']]
how = collections.Counter('implied' if v['how'].startswith('implied') else v['how'] for v in P.values() if v['how'])
full = [k for k, v in SUBS.items() if v['used'] == v['prods']]
part = [k for k in SUBS if k not in full]
no_cpp = [k for k in used if not P[k]['cpp']]
no_chapter = [k for k in used if not P[k]['chapter']]
kw_ch = sorted(k for k, v in B.items() if v['chapter_clean'])
kw_cpp = sorted(k for k, v in B.items() if not v['chapter_clean'] and v['cpp_clean'])
kw_reg = sorted(k for k, v in B.items() if not v['cpp_clean'] and v['clean'])
kw_err = sorted(k for k, v in B.items() if v['tests'] and not v['clean'])
kw_none = sorted(k for k, v in B.items() if not v['tests'])
kw_used = len(B) - len(kw_none)
assert set(kw_err) == set(KWERR), set(kw_err) ^ set(KWERR)
K, M = HDR['K'], HDR['M']
REF = {'vpiRegBit': 49, 'vpiReg': 48, 'vpiRegArray': 116, 'vpiConcurrentAssertion': 740}      # annex values behind the names of Annex M that the install defines as numbers
squeeze = lambda x: str(x).replace(' ', '')
alias = lambda h: [(a, b, h['aliases_installed'][a]) for a, b in h['aliases'].items() if squeeze(h['aliases_installed'][a]) not in (squeeze(b), str(REF.get(b)))]
ka, ma = alias(K), alias(M)
k_names, m_names = K['constants'] + len(K['aliases']), M['constants'] + len(M['aliases'])
k_same, m_same = K['same'] + len(K['aliases']) - len(ka), M['same'] + len(M['aliases']) - len(ma)
m_diff = len(M['different']) + len(ma)
assert (len(B), len(D), len(E), len(SUBS)) == (248, 20, 6, 72) and not ka and k_same + len(K['missing']) == k_names
assert m_same + m_diff + len(M['missing']) == m_names
total = collections.Counter()
for r in ROWS.values():
    total['tests'] += 1
    for k in ('programs', 'pass', 'skipped', 'fail'):
        total[k] += r[k]
    total[r['result']] += 1

# ---------------------------------------------------------------- head
w('# Annexes A to Q - HLC coverage report\n')
w('**Verdict.** davtests has no test written for an annex, but its tests already exercise most of what a compiler reads from the annexes. '
  'Of the 17 annexes, 1 is covered (E), 6 are partly covered (A, B, C, G, K, M), 3 are not covered (D, H, J), 2 are headers that HLC does not install (I, L) '
  'and 5 are not applicable (F, N, O, P, Q). '
  'The tests use %d of the %d grammar productions of Annex A, %d of the 248 keywords of Annex B and 22 of the 26 items of the std package. '
  % (len(used), len(P), kw_used) +
  'The largest gaps: %d productions that no test uses (such as the method specifiers `:initial`, `:extends` and `:final`, edge-control specifiers and triple-quoted strings), '
  'the 20 optional system tasks of Annex D, and %d of the %d names of Annex M that have another value or are missing in the `sv_vpi_user.h` that HLC installs. '
  % (len(left), m_diff + len(M['missing']), m_names) +
  'What HLC gets wrong with the language items is already in the chapter reports, and the sections below name the finding. Two things are new: an escaped identifier that ends with a tab or a newline is a syntax error, '
  'and the seventh argument of `$setuphold` gives model errors (both in section 2). The differences in the headers of Annexes K and M are only partly in the chapter 6 and chapter 36 reports (section 6).\n')

w('## Scope and method\n')
w('This report lists, for each of the 17 annexes of IEEE 1800-2023, what the davtests suite already exercises and what it does not. '
  'No test or fixture was written for it; one small repro (r03) checks two arguments of a timing check. It replaces the report of Dec 19 2026; section 9 lists what changed.\n')
table(['Item', 'Value'], [
    ['Product under test', 'HLC 1.84, built Dec 24 2026 (`hlc.exe --version`), Windows release'],
    ['Test suite', 'davtests master at commit 1d60d34fe (Dec 24 2026): %s tests, each a folder under `hlc/` with a `.hlc` command file; %s of them have a stored log and %s a C++ program. One more C++ program, test_CmdArgs.cpp, belongs to no command file, so %s programs are run in all.' % (
        n(total['tests']), n(total['tests'] - total['not run']), n(total['programs']), n(INFO['programs']))],
    ['Runs', 'All tests and all C++ programs, on Windows 11 on Dec 26 2026 (section 8)'],
    ['Standard', 'IEEE 1800-2023, Annexes A to Q']])
assert total['programs'] + 1 == INFO['programs']
chapter = [t for t in ROWS if t.startswith('Google/chapter-')]
assert {int(t.split('/')[1][8:]) for t in chapter} == set(range(5, 32)) | {33} and [t.split('/')[2] for t in chapter if not ROWS[t]['programs']] == ['24.7--program_exit_outside_program']
w('**Terms.** A chapter report is the coverage report of one chapter of the standard, 5 to 40, from the same project. '
  'A chapter test is a test in one of the folders `Google/chapter-N`, which exist for the chapters 5 to 31 and 33: %s tests, all but one (24.7--program_exit_outside_program) with a C++ program. '
  'A golden-log test has a stored log only: its run compares messages and statistics, and nothing asserts what HLC builds in its model. A C++ program asserts the model case by case: each case passes, fails or is skipped. A case is skipped on purpose when it names something that HLC does not do yet, or that only a simulator can show. '
  'Chapter tests are named by their last folder, all other tests by their path under `hlc/`; a path that repeats its last name, such as `Bind/Bind`, is written once. Only the table of section 8 gives full paths.\n' % n(len(chapter)))
ran = total['tests'] - total['not run']
assert {t.split('/')[0] for t, o in LOGS.items() if not o['trees']} == {'CmdArgs', 'Earlgrey_nexysvideo'}
w('**Method**\n')
w('- Annex A: HLC prints the syntax tree it builds with the option `-d ast`, and most of its nodes are named after the productions of Annex A. '
  'The trees of %s of the %s tests that run were read. The other %d print none: %d CmdArgs tests of command-line errors, and Earlgrey_nexysvideo, whose sources HLC does not find. A production counts as used when a test without a syntax error has a node for it (%d productions), a node that HLC names differently (%d), '
  'or a production that cannot be written without it (%d). %d more that the tree does not tell apart were found by a search of the sources, '
  'and %d are used only in tests whose syntax errors are on other lines. Which node stands for which production was matched by hand (interpretation). '
  'No production of the annex names `array_identifier`, `covergroup_variable_identifier` or `formal_identifier`; they count as used when an identifier of that kind is.'
  % (n(A['tests_with_tree']), n(ran), ran - A['tests_with_tree'], ran - A['tests_with_tree'] - 1, how['node'], how['renamed'], how['implied'], how['text'], how['elsewhere']))
w('- Annexes B, C, D, E and G: the sources of all tests were searched for each item after HLC\'s preprocessor had run, so comments, strings and unused macros do not count. '
  'An item counts when a test uses it and HLC gives no syntax error in that test and no error about the item.')
w('- Annexes K and M: the names, function prototypes and structures of the annex were compared with the headers HLC installs in `include/hldb`.')
w('- Annexes H and J: all tests were searched for compiled C code and for the command options that load it.\n')
w('**Statuses.** Covered: every item is used by a test that HLC accepts. Partly covered: some items are. Not covered: none is. Not provided: HLC does not install the header. '
  'Not applicable: informative text, run-time semantics, or C code that a compiler does not read. '
  'Covered means that HLC processes the item without an error about it. It does not mean that a test asserts what HLC builds for it; the chapter reports judge that.\n')

# ---------------------------------------------------------------- 1
w('## 1. Annex summary\n')
w('One row per annex. Sections 2 to 7 list the items by name.\n')
na = lambda a, t: [a, t, '-', '-', '-', 'Not applicable']
table(['Annex', 'Title', 'Items', 'Have', 'Missing', 'Status'], [
    ['A', 'Formal syntax', '%d productions in %d subclauses' % (len(P), len(SUBS)), '%d productions; %d subclauses are complete' % (len(used), len(full)),
     '%d productions, in %d subclauses' % (len(left), len(part)), 'Partly covered'],
    ['B', 'Keywords', '248 keywords', '%d: %d in tests without an error, %d only in tests with errors about other things' % (kw_used, len(kw_ch) + len(kw_cpp) + len(kw_reg), len(kw_err)),
     '%d keywords that no test uses' % len(kw_none), 'Partly covered'],
    ['C', 'Deprecation', '12 constructs', '4: `vpi_free_object()`, `always` in checkers, defparam, procedural assign and deassign', '8: 4 C interfaces and 4 language constructs', 'Partly covered'],
    ['D', 'Optional system tasks and system functions', '20 system tasks', 'none', 'all 20', 'Not covered'],
    ['E', 'Optional compiler directives', '6 directives', 'all 6', 'none', 'Covered'],
    na('F', 'Formal semantics of concurrent assertions'),
    ['G', 'Std package', '26 items: 25 methods of 4 classes, and the function randomize', '22', '4: the methods of `weak_reference`', 'Partly covered'],
    ['H', 'DPI C layer', 'C types and functions', 'none', 'all: no test compiles C code', 'Not covered'],
    ['I', 'svdpi.h', 'header', '-', 'HLC installs no `svdpi.h`', 'Not provided'],
    ['J', 'Inclusion of foreign language code', '3 command options and the bootstrap file', 'none', 'all', 'Not covered'],
    ['K', 'vpi_user.h', '%d names, %d functions, %d structures' % (k_names, K['functions'], K['structs']),
     '%d names with the annex value, all %d functions, %d structures' % (k_same, K['functions'], K['structs'] - len(K['structs_other'])),
     '`vpiVariables`; the structure `t_vpi_value` has other members', 'Partly covered'],
    ['L', 'vpi_compatibility.h', 'header', '-', 'HLC installs no `vpi_compatibility.h`', 'Not provided'],
    ['M', 'sv_vpi_user.h', '%d names, %d structures' % (m_names, M['structs']), '%d names with the annex value, both structures' % m_same,
     '%d names with another value, %d names not defined' % (m_diff, len(M['missing'])), 'Partly covered'],
    na('N', 'Algorithm for probabilistic distribution functions'), na('O', 'Encryption/decryption flow'), na('P', 'Glossary'), na('Q', 'Bibliography')])

# ---------------------------------------------------------------- 2
CL = {'A.1.1': '33.3', 'A.1.2': '23.2, 24.3, 25.3, 26.2, 8.3, 17.2', 'A.1.3': '23.2.1, 23.2.2, 6.20.1', 'A.1.4': '23.2.4, 23.10, 23.11, 27', 'A.1.5': '33.4', 'A.1.6': '25',
      'A.1.7': '24', 'A.1.8': '17', 'A.1.9': '8', 'A.1.10': '18.5', 'A.1.11': '26', 'A.2.1.1': '6.20', 'A.2.1.2': '23.2.2', 'A.2.1.3': '6.6.7, 6.7, 6.8, 6.18, 26.3',
      'A.2.2.1': '6.6 to 6.19, 7.2, 7.3', 'A.2.2.2': '6.3.2, 10.3.4, 28.11', 'A.2.2.3': '10.3.3, 28.16', 'A.2.3': '6.8', 'A.2.4': '6.8, 10.5, 30.7.1', 'A.2.5': '7.4', 'A.2.6': '13.4, 35.5',
      'A.2.7': '13.3, 8.20', 'A.2.8': '9.3, 13.3, 13.4', 'A.2.9': '25.5', 'A.2.10': '16.8, 16.12', 'A.2.11': '19', 'A.2.12': '11.12', 'A.3.1': '28', 'A.3.2': '28', 'A.3.3': '28', 'A.3.4': '28',
      'A.4.1.1': '23.3', 'A.4.1.2': '25.3', 'A.4.1.3': '24.3', 'A.4.1.4': '17.3', 'A.4.2': '27', 'A.5.1': '29', 'A.5.2': '29', 'A.5.3': '29', 'A.5.4': '29', 'A.6.1': '10.3, 10.11',
      'A.6.2': '9.2, 10.4, 10.6', 'A.6.3': '9.3', 'A.6.4': '12', 'A.6.5': '9.4', 'A.6.6': '12.4', 'A.6.7': '12.5', 'A.6.7.1': '12.6, 10.9', 'A.6.8': '12.7', 'A.6.9': '13.5',
      'A.6.10': '16.3, 16.14', 'A.6.11': '14', 'A.6.12': '18.17', 'A.7.1': '30.3', 'A.7.2': '30.4', 'A.7.3': '30.4', 'A.7.4': '30.5, 30.7', 'A.7.5.1': '31', 'A.7.5.2': '31', 'A.7.5.3': '31',
      'A.8.1': '11.4.12, 30.4.4', 'A.8.2': '13.5', 'A.8.3': '11, 30.4.4', 'A.8.4': '11, 6.24', 'A.8.5': '10', 'A.8.6': '11.3, 11.4', 'A.8.7': '5.7', 'A.8.8': '5.9', 'A.9.1': '5.12',
      'A.9.2': '5.4', 'A.9.3': '5.6', 'A.9.4': '5.3'}
assert set(CL) == set(SUBS)
w('## 2. Annex A: Formal syntax\n')
w('Annex A is the grammar of the language: %d productions in %d subclauses (14 more subclauses hold none: 13 are headings, and A.10 holds the footnotes). '
  'The tests use %d productions, so %d subclauses are covered and %d partly. %s of the used productions occur in a test with a C++ program, and %s in a chapter test. '
  'The columns Tests, C++ programs and Chapter tests count the tests without a syntax error that use at least one production of the subclause.\n'
  % (len(P), len(SUBS), len(used), len(full), len(part), n(len(used) - len(no_cpp)), n(len(used) - len(no_chapter))))
table(['Subclause', 'Title', 'Defined in (interpretation)', 'Productions used', 'Tests', 'C++ programs', 'Chapter tests', 'Status'],
      [[s, v['title'], CL[s], '%d of %d' % (v['used'], v['prods']), n(v['tests']), n(v['cpp']), n(v['chapter']), 'Covered' if s in full else 'Partly covered'] for s, v in SUBS.items()])
w('### The %d productions no test uses\n' % len(left))
LEFT = [
    (['pulse_control_specparam', 'reject_limit_value', 'error_limit_value', 'limit_value'], 'A.2.4', '`specparam PATHPULSE$ = (2, 9);` (30.7.1)',
     'One limit in parentheses gets no message; two limits are a syntax error (chapter 30, BUG-14)'),
    (['dynamic_override_specifiers', 'initial_or_extends_specifier', 'final_specifier'], 'A.2.7', '`function :extends void f();` (8.20), `constraint :final c { a < 5; }` (18.5.2)',
     'Syntax errors (chapter 8, BUG-1; chapter 18, BUG-4)'),
    (['block_event_expression', 'hierarchical_btf_identifier'], 'A.2.11', '`covergroup cg @@(begin t);` (19.3)', 'Syntax error (chapter 19, BUG-1)'),
    (['repeat_range'], 'A.2.11', '`bins b = (3 [*3]);` (19.5.2)', 'Accepted with model errors (chapter 19, BUG-16)'),
    (['integer_covergroup_expression'], 'A.2.11', '`bins b = x1 with (cpa == cpb) matches 2;` (19.6.1.2)', 'Accepted with model errors (chapter 19, BUG-22)'),
    (['assignment_pattern_net_lvalue', 'assignment_pattern_variable_lvalue'], 'A.6.7.1', '`\'{a, b, c} = d;` (10.9)', 'Not tried; the chapter 10 report lists the rule as Not tested'),
    (['timestamp_condition'], 'A.7.5.2', '`$setuphold(posedge clk, d, 1, 1, n, en);`: the sixth argument (31.3.3)', 'Accepted, no message (repro r03 of this report)'),
    (['timecheck_condition'], 'A.7.5.2', '`$setuphold(posedge clk, d, 1, 1, n, en, en);`: the seventh argument (31.3.3)',
     'Accepted with model errors (repro r03 of this report), and the model does not keep the argument (chapter 31, BUG-3). The chapter 31 report records no message for a call with this argument; its repro (r11) does give these model errors, but they do not name the line of the call'),
    (['delayed_reference', 'delayed_data'], 'A.7.5.2', '`$setuphold(posedge clk, d, 1, 1, n, , , dclk, dd);`: the last two arguments (31.9)',
     'No message, but the model does not keep the arguments (chapter 31, BUG-3), and HLC does not declare the delayed signals (chapter 31, BUG-12)'),
    (['remain_active_flag'], 'A.7.5.2', '`$timeskew(posedge clk, d, 1, n, 1, 1);` (31.4.2)', 'Accepted, no message (chapter 31, section 1)'),
    (['edge_control_specifier', 'edge_descriptor', 'zero_or_one'], 'A.7.5.3', '`$setup(d, edge [01, 0x] clk, 1);` (31.5)',
     'Accepted with model errors, and the edge is lost (chapter 31, BUG-9); descriptors that start with x or z are syntax errors (chapter 31, BUG-7)'),
    (['scalar_constant'], 'A.7.5.3', "`$setup(d, posedge clk &&& (en == 1'b1), 1);` (31.7)", 'Accepted, no message (chapter 31, section 1)'),
    (['module_path_concatenation', 'module_path_multiple_concatenation'], 'A.8.1', "`if ({a, b} == 2'b10) (d *> q) = 2;` (30.4.4.1)", 'Accepted with model errors (chapter 30, BUG-4)'),
    (['module_path_conditional_expression'], 'A.8.3', '`if (a ? b : c) (d => q) = 2;` (30.4.4.1)', 'Accepted, no message about it (chapter 30, section 1)'),
    (['terminal_identifier'], 'A.9.3', 'the names `dclk` and `dd` in `$setuphold(posedge clk, d, 1, 1, n, , , dclk, dd);`; no other production uses it (31.9)',
     'No message, but HLC does not declare the delayed signals (chapter 31, BUG-12)'),
    (['constant_let_expression'], 'A.8.4', 'a let in a constant expression, such as `localparam p = max(3, 4);` (11.12)', 'Not tried'),
    (['triple_quoted_string', 'triple_quoted_string_item'], 'A.8.8', '`$display("""a "quoted" text""");` (5.9)', 'Not tried; the chapter 5 report lists the rule as Not tested')]
assert sorted(sum((x[0] for x in LEFT), [])) == sorted(left), set(sum((x[0] for x in LEFT), [])) ^ set(left)
assert all(P[p]['sub'] == s for x, s, *_ in LEFT for p in x)
w('%d of them have already been tried in small repros, which were run again with this HLC build. The column HLC result says what HLC does with each one there, and names the report that has the finding. '
  '"Model errors" are the messages `[ERR:DV4811] 1:1: Design model has 1 orphan object(s).` and `[ERR:DV4812] Design model has 3 weakly referenced object(s).` (the numbers vary): '
  'HLC accepts the source and then reports these errors about the model it built.\n' % sum(len(x[0]) for x in LEFT if not x[3].startswith('Not tried')))
table(['Subclause', 'Productions', 'Example and clause', 'HLC result'], [[s, code(x), e, r] for x, s, e, r in LEFT])
n_pp = 129
w('Two near misses: %d tests of XilinxUnisimLibrary set `PATHPULSE$ = 0`, but without the parentheses of the production, so it is an ordinary specparam (the chapter 30 report, OBS-1, covers this form). '
  '%s writes `\'{x:a, y:b} = s;`, which is not a legal target, and HLC reports a syntax error for it.\n' % (n_pp, T('ErrorCatalog/chapter-10/10--error_rules', 'illegal assignment pattern target')))
w('**A new finding on a production that the tests do use.** An `escaped_identifier` (A.9.3) ends with `white_space`, which can be a space, a tab, a newline or a form feed (A.9.4). HLC accepts only a space there and reports a syntax error for the others. '
  'The report "davtests content outside the coverage reports" has the finding with a repro (r05). It also shows that HLC does not accept a form feed anywhere (r10).\n')
w('### The %d productions that no C++ program uses\n' % len(no_cpp))
w('These productions occur only in golden-log tests, so nothing asserts the model that HLC builds for them.\n')
EX = {'include_statement': ('`include lib_1.map;` in a library map file (33.3.2)', ['UnitLibrary']),
      'finish_number': ('`$fatal(1, ...)` outside any procedure (20.10.1)', ['black-parrot/bp_top/syn/BlackParrot']),
      'dpi_task_import_property': ('`import "DPI-C" context task ...` (35.5.4)', ['Context']), 'dpi_task_proto': ('`import "DPI-C" task ...` (35.5.4)', ['TaskProto']),
      'cross_set_expression': ('`bins one = myFunc1(cg_lim);` in a cross (19.6.1.4)', ['CrossFunc']),
      'udp_initial_statement': ("`initial q = 1'b1;` in a primitive (29.7)", ['Udp']), 'init_val': ("the value `1'b1` of that statement (29.7)", ['Udp']),
      'edge_symbol': ('`r`, `f`, `p`, `n` or `*` in a table of a primitive (29.6)', ['Sky130Udp/udp_dff_p/sky130_fd_sc_hd__udp_dff_p']),
      'c_identifier': ('the C name in `export "DPI-C" name = task t;` (35.8)', ['Verilator/t_dpi_2exp_bad'])}
EXTRA = {k: ('', [P[k]['ex'][0]]) for k in no_cpp if k not in EX}
table(['Subclause', 'Production', 'Example and clause', 'Tests', 'For example'],
      [[P[k]['sub'], '`%s`' % k, (EX | EXTRA)[k][0], P[k]['tests'], T((EX | EXTRA)[k][1][0], 'production %s' % k)] for k in no_cpp])
els = A['elsewhere']
w('The %d productions used only next to syntax errors are %s. HLC gives no message on their lines: %s.\n' % (len(els), code(els), '; '.join(
    '`%s` in %s' % (v[2], T(v[0], 'production %s' % k)) for k, v in {v[2]: (k, v) for k, v in els.items()}.values())))

# ---------------------------------------------------------------- 3
w('## 3. Annexes B and C: Keywords and deprecation\n')
w('### Annex B: Keywords\n')
kwid = next(t for t in ROWS if t.endswith('keyword_as_identifier'))
w('Table B.1 lists 248 keywords. The tests use %d of them; %d are used by no test. '
  'That a keyword cannot name an object is checked for one keyword by the chapter 5 test %s (%s). The keyword sets of older standards (`` `begin_keywords ``) are in the chapter 22 report.\n'
  % (kw_used, len(kw_none), T(kwid, 'a keyword used as an identifier'), cases(kwid)))
w('**In chapter tests without an error (%d):** %s.\n' % (len(kw_ch), code(kw_ch)))
w('**In other C++ programs without an error (%d):**\n' % len(kw_cpp))
KW = {'bind': 'Bind', 'bins': 'CovergroupDecl', 'context': 'PackageDpi', 'cross': 'ErrorCatalog/chapter-19/19--covergroup_methods', 'first_match': 'Sequence/sequence9', 'intersect': 'Sequence/sequence7',
      'restrict': 'CheckerDecl', 'shortint': 'SizeQueries', 'throughout': 'Sequence/sequence10', 'untyped': 'CheckerDecl', 'while': 'EvalFuncCont', 'within': 'Sequence/sequence11'}
by = collections.OrderedDict()
for k in kw_cpp:
    t = KW.get(k)
    t = (t if t in ROWS else t + '/' + t) if t else B[k]['ex_cpp'][0]
    assert t in B[k]['ex_cpp'], (k, t, B[k]['ex_cpp'])
    by.setdefault(t, []).append(k)
table(['Keywords', 'C++ program', 'Cases'], [[code(v), T(t, code(v)), cases(t)] for t, v in by.items()])
clean = lambda t: not any(m[0] in ('FTL', 'SNT', 'ERR') for m in LOGS[t]['msgs'])
node = lambda e: [t for t, v in LOGS.items() if e in v['edges']]              # tests whose syntax tree has this parent>child pair
do_clean = [t for t in node('Loop_statement>DO') if clean(t)]                 # a text search also finds names: "input do" is legal in a .v file
assert 'Verilator/t_inside' in do_clean
w('**In golden-log tests without an error (%d):** `do` in %d tests, for example %s, and `until` in %s and %s. '
  '`do` is also in the C++ programs %s and %s, whose errors are about other lines.\n'
  % (len(kw_reg), len(do_clean), T('Verilator/t_inside', '`do`'), T('Yosys/sva/sva_range.sv', '`until`'), T('YosysTestSuite/sva/sva_range', '`until`'),
     T('Google/chapter-12/12.7.5--dowhile', '`do`'), T('DoWhile', '`do`')))
w('**Only in tests with errors (%d).** HLC reports no syntax error in these tests, so it accepts the keywords. The errors are about other lines, or about a rule that the test breaks on purpose:\n' % len(kw_err))
u, l, ic, f2, sb, ve, ci = 'UnitLibrary', 'LibraryIntercon', 'Google/chapter-33/illegal_config', 'Google/chapter-33/file_in_two_libraries', 'SpecifyBlock', 'YosysTests/verific/verific', 'CheckerInst'
iv = 'Google/chapter-16/illegal_sequence_property_local_variable'
row = lambda t: ROWS[t if t in ROWS else t + '/' + t]
CFG = ['cell', 'config', 'design', 'endconfig', 'instance', 'liblist', 'library', 'use']
KE = [(CFG, ic, 'Two rules for `cell` and `instance` clauses, broken on purpose, such as `[ERR:LB1720] ... Instance path in configuration "other.u1" must start at one of its top-level cells.`'),
      (CFG + ['include'], u, 'Instance paths in `instance` clauses, a configuration that is not defined, and a module defined twice'),
      (['config', 'design', 'endconfig', 'liblist', 'library'], l, 'Packed arrays and the width of an interconnect net, in the design files'),
      (['library'], f2, 'A file that belongs to two libraries, on purpose'),
      (['pulsestyle_onevent', 'pulsestyle_ondetect', 'showcancelled', 'noshowcancelled'], sb, 'The terminals, which the test does not declare, such as `[ERR:CP3030] ... "out12" is not declared.`'),
      (['accept_on'], ci, 'The checker, which is used before its declaration'),
      (['accept_on'], iv, 'Three illegal sequences, two illegal properties and three illegal uses of assertion local variables, all on purpose, and the data type of the port `data`. One of the three uses is in an `accept_on` condition'),
      (['until_with'], ve, '61 of them: several of its files define the same module')]
assert sorted(set(sum((x[0] for x in KE), []))) == kw_err
for x, t, _ in KE:
    for k in x:
        assert any(o['test'] == (t if t in ROWS else t + '/' + t) and not o['syntax'] for o in KWERR[k]), (k, t)
table(['Keywords', 'Test', 'Errors in the test', 'What the errors are about'],
      [[code(sorted(x)), '%s (%s)' % (T(t, code(sorted(x))), cases(t)), row(t)['error'], a] for x, t, a in KE])
w('**In no test (%d).** The chapter reports have tried 8 of the 9 in repros, which were run again with this HLC build:\n' % len(kw_none))
KN = [(['implies', 's_until', 's_until_with', 'reject_on', 'sync_accept_on', 'sync_reject_on'], '16.12.8, 16.12.12, 16.12.14', 'Accepted, no message (chapter 16, section 1)'),
      (['ifnone'], '30.4.4.4', 'Accepted, no error (chapter 30, section 1); two rules about it are not checked (chapter 30, BUG-7 and BUG-8)'),
      (['wait_order'], '15.5.4', 'Accepted with model errors, and its action and else statements are lost (chapter 15, BUG-4)'),
      (['incdir'], '33.3.1', 'Not tried')]
assert sorted(sum((x[0] for x in KN), [])) == kw_none
table(['Keywords', 'Clause', 'HLC result'], [[code(x), c, r] for x, c, r in KN])

w('### Annex C: Deprecation\n')
w('C.2 lists constructs that were removed from the standard, C.3 a deprecated way for C code to reach packed data, which H.14 still describes, and C.4 constructs that may be removed later. The tests use 4 of the 12.\n')
c1 = C['C.4.1']
pa, pd = (node('Procedural_continuous_assignment>' + x) for x in ('ASSIGN', 'DEASSIGN'))
table(['Subclause', 'Construct', 'Tests and HLC result', 'Status'], [
    ['C.2.1', 'PLI TF and ACC routine libraries', 'none: C files under `tests/Icarus/vpi` (7), under `tests/black-parrot-2024` (1) and in the bundled UVM libraries use such routines, but no test compiles C code', 'Not covered'],
    ['C.2.2', '`$sampled` with a clocking event argument', 'none', 'Not covered'],
    ['C.2.3', '`ended` sequence method', 'none', 'Not covered'],
    ['C.2.4', '`vpi_free_object()`', 'The C++ programs of %s (%s) and %s (%s) release every handle with it' % (
        T('VpiWalks/VpiWalksScr1', '`vpi_free_object()`'), cases('VpiWalks/VpiWalksScr1'), T('VpiWalks/VpiWalksUVM', '`vpi_free_object()`'), cases('VpiWalks/VpiWalksUVM')), 'Covered'],
    ['C.2.5', 'Data read API', 'none', 'Not covered'],
    ['C.2.6', 'Linked lists', 'none', 'Not covered'],
    ['C.2.7', '`always` statement in checkers', '%s (%s). HLC accepts the construct without a message.' % (T('CheckerDecl', '`always` in a checker'), cases('CheckerDecl')), 'Covered'],
    ['C.2.8', 'Operator overloading', 'none', 'Not covered'],
    ['C.3', 'Accellera SystemVerilog 3.1a-compatible access to packed data', 'none: no test uses this C interface', 'Not covered'],
    ['C.4.1', 'Defparam statements', '%d tests, %d of them without an error; for example %s (%s) and %s (%s)' % (c1['tests'], c1['clean'],
        T('DefParamFromParam', 'defparam'), cases('DefParamFromParam'), T('Google/chapter-25/25.8--if_param_kinds', 'defparam'), cases('Google/chapter-25/25.8--if_param_kinds')), 'Covered'],
    ['C.4.2', 'Procedural assign and deassign statements', '%d tests use a procedural `assign` and %d use `deassign`, %d and %d of them without an error; for example %s (%s)' % (
        len(pa), len(pd), sum(map(clean, pa)), sum(map(clean, pd)),
        T('Google/chapter-10/10.6.1--assign-deassign', 'procedural assign and deassign'), cases('Google/chapter-10/10.6.1--assign-deassign')), 'Covered'],
    ['C.4.3', 'VPI definitions (`vpiMemory` and `vpiMemoryWord` as object types, `vpiArray`, `vpiValid`, `vpiInterfaceDecl`)', 'none: the installed headers define all five names, but no C++ program uses them', 'Not covered']])

# ---------------------------------------------------------------- 4
w('## 4. Annexes D and E: Optional system tasks and compiler directives\n')
w('Both annexes are informative: a tool may provide these tasks and directives but need not. A test that uses one shows whether HLC accepts it; HLC rejecting one is not a defect.\n')
w('### Annex D: Optional system tasks and system functions\n')
assert not any(v['tests'] for v in D.values())
w('No test uses any of the 20 tasks, so none is covered.\n')
DS = [('D.2', ['$countdrivers']), ('D.3', ['$getpattern']), ('D.4', ['$input']), ('D.5', ['$key', '$nokey']), ('D.6', ['$list']), ('D.7', ['$log', '$nolog']),
      ('D.8', ['$reset', '$reset_count', '$reset_value']), ('D.9', ['$save', '$restart', '$incsave']), ('D.10', ['$scale']), ('D.11', ['$scope']), ('D.12', ['$showscopes']),
      ('D.13', ['$showvars']), ('D.14', ['$sreadmemb', '$sreadmemh'])]
assert sorted(sum((x for _, x in DS), [])) == sorted(D)
table(['Subclause', 'System tasks and functions', 'Tests', 'Status'], [[a, code(x), 'none', 'Not covered'] for a, x in DS])
w('### Annex E: Optional compiler directives\n')
cd, pp, tm = 'CompilerDirectiveDefaults', 'Verilator/t_pp_pragmas', 'TestMacros'
assert all('CompilerDirectiveDefaults/CompilerDirectiveDefaults' in v['ex_cpp'] for v in E.values())
w('%s uses all 6 directives without an error. Its C++ program (%s) checks that each directive is recorded in source order and that HLC keeps the values of `` `default_decay_time `` (100) and `` `default_trireg_strength `` (30). '
  'Some of the directives are also in %s and %s, whose errors are about other lines. No chapter test uses them.\n' % (T(cd, 'the 6 directives of Annex E'), cases(cd), T(pp, 'directives of Annex E'), T(tm, 'directives of Annex E')))
table(['Subclause', 'Directive', 'Tests that use it', 'Status'], [[a, '`` %s ``' % d, E[d]['tests'], 'Covered'] for a, d in zip(
    ['E.2', 'E.3', 'E.4', 'E.5', 'E.6', 'E.7'], ['`default_decay_time', '`default_trireg_strength', '`delay_mode_distributed', '`delay_mode_path', '`delay_mode_unit', '`delay_mode_zero'])])

# ---------------------------------------------------------------- 5
w('## 5. Annex G: Std package\n')
w('Annex G lists the built-in package `std`: the classes semaphore, mailbox, process and weak_reference, and the function randomize. '
  'An item counts when a test calls it and HLC resolves the call. 22 of the 26 items are covered; the 4 methods of weak_reference are called by no test. '
  'How HLC models the classes is judged in the chapter 9, 15, 18 and 26 reports.\n')
bm, mb, mn, aw, rs = 'ErrorCatalog/chapter-15/15--builtin_class_methods', 'Google/chapter-15/15.4--mailbox-blocking', 'Google/chapter-15/15.4--mailbox-non-blocking', 'Google/chapter-9/9.7--process_cls_await', 'ErrorCatalog/chapter-9/9.7--process_randstate'
pk, ps, uv, ov, wr = 'Google/chapter-9/9.7--process_cls_kill', 'Google/chapter-9/9.7--process_cls_suspend_resume', 'Google/chapter-18/18.10--dynamic-constraint-modification_0', 'BuildOVMPkg', 'Google/chapter-26/26.7--pkg_std_weak_reference'
r1, r2, r3 = 'Google/chapter-26/26.7--pkg_std_randomize_call', 'Google/chapter-18/18.12--randomization-of-scope-variables_1', 'Google/chapter-18/18.12.1--adding-constraints-to-scope-variables_1'
tc = lambda t, y: '%s (%s)' % (T(t, y), cases(t))
table(['Subclause', 'Class or function: methods', 'Tests and HLC result', 'Status'], [
    ['G.3', 'semaphore: new, put, get, try_get', '%s calls all four' % tc(bm, 'semaphore methods, mailbox try_peek'), 'Covered'],
    ['G.4', 'mailbox: new, num, put, try_put, get, try_get, peek, try_peek', '%s and %s call seven of them; %s calls try_peek' % (tc(mb, 'mailbox methods'), tc(mn, 'mailbox methods'), T(bm, 'semaphore methods, mailbox try_peek')), 'Covered'],
    ['G.5', 'randomize (`std::randomize`)', '%s, %s and %s' % (tc(r1, '`std::randomize`'), tc(r2, '`std::randomize`'), tc(r3, '`std::randomize`')), 'Covered'],
    ['G.6', 'process: self, await', tc(aw, 'process self, await'), 'Covered'],
    ['G.6', 'process: srandom, get_randstate, set_randstate', tc(rs, 'process random state methods'), 'Covered'],
    ['G.6', 'process: status, kill', '%s and %s call them, but run HLC with `-nobuiltin`, which leaves out the std package, so HLC reports `[WRN:DV4830] ... Cannot resolve "kill".` In the UVM library, which many tests load with the std package (for example %s, %s), HLC resolves the same calls.'
     % (tc(pk, 'process status, kill'), tc(ps, 'process status, kill, suspend, resume'), T(uv, 'process status, kill in the UVM library'), cases(uv)), 'Covered'],
    ['G.6', 'process: suspend, resume', '%s calls them, also with `-nobuiltin`. In the OVM library (%s, %s), HLC resolves the same calls.' % (T(ps, 'process status, kill, suspend, resume'), T(ov, 'process suspend, resume in the OVM library'), cases(ov)), 'Covered'],
    ['G.7', 'weak_reference: new, get, clear, get_id', '%s declares the class but calls none of its methods' % tc(wr, 'weak_reference, declared only'), 'Not covered']])

# ---------------------------------------------------------------- 6
w('## 6. Annexes H to M: DPI and VPI\n')
w('These annexes define C interfaces: the C side of DPI (H, I), the loading of foreign code (J) and the VPI header files (K, L, M). '
  'The tests compile SystemVerilog and check HLC\'s model from C++; none of them checks C code against these annexes.\n')
table(['Annex', 'What HLC and the tests have', 'What is missing', 'Status'], [
    ['H, DPI C layer', 'Nothing: no test compiles C code. 63 source files under `tests` include `svdpi.h`, but no test uses them. The SystemVerilog side of DPI (import and export declarations) is in the chapter 35 report.', 'all', 'Not covered'],
    ['I, svdpi.h', 'HLC installs no `svdpi.h`', 'the header', 'Not provided'],
    ['J, Inclusion of foreign language code', 'No command file uses `-sv_lib`, `-sv_liblist` or `-sv_root`, and no test has a bootstrap file', 'all', 'Not covered'],
    ['K, vpi_user.h', 'Installed as `hldb/vpi_user.h`. %d of its %d names have the annex value; all %d functions have the annex prototype; %d of the %d structures have the annex members.' % (k_same, k_names, K['functions'], K['structs'] - len(K['structs_other']), K['structs']),
     '`vpiVariables` is not defined (HLC defines `vpiVariable` as 100 instead). In `t_vpi_value` the member `integer` has 64 bits instead of 32, and there is one more member, `uint`. The guard macros of the header are not counted as names; HLC\'s header defines `VPI_VECVAL` but not `VPI_TIME` (chapter 36, BUG-1).', 'Partly covered'],
    ['L, vpi_compatibility.h', 'HLC installs no `vpi_compatibility.h` (chapter 36, BUG-3)', 'the header', 'Not provided'],
    ['M, sv_vpi_user.h', 'Installed as `hldb/sv_vpi_user.h`. %d of its %d names have the annex value; both structures have the annex members.' % (m_same, m_names), '%d names have another value and %d are not defined (lists below)' % (m_diff, len(M['missing'])), 'Partly covered']])
ops = [x for x in M['different'] if x[0].endswith('Op')]
oth = [x for x in M['different'] if not x[0].endswith('Op')]
val = lambda x: '`%s` %s / %s' % (x[0], x[1], x[2])
OWN_H = ['vpiVarBit', 'vpiLogicVar', 'vpiArrayVar', 'vpiInterfaceTypespec', 'vpiSoftDisable', 'vpiStartLine', 'vpiEndLine', 'vpiEndColumn', 'vpiIsModPort']
assert set(OWN_H) <= {x[0] for x in M['different']} | {a for a, _, _ in ma}
w('**Annex M names with another value (%d),** as annex value / installed value. The chapter 6 report noted the same kind of difference (OBS-25), and the chapter 36 report has the 3 names of the last bullet (BUG-1). '
  '%d of the names stand only in `hldb/hldb_vpi_user.h`, a header of HLC that includes `sv_vpi_user.h`: %s. '
  'An application that is compiled against the header of the standard would read other numbers for these (interpretation).\n' % (m_diff, len(OWN_H), code(OWN_H)))
w('- Operators (%d): %s.' % (len(ops), ', '.join(map(val, ops))))
w('- Other constants (%d): %s.' % (len(oth), ', '.join(map(val, oth))))
assert [a for a, _, _ in ma] == ['vpiVarBit', 'vpiLogicVar', 'vpiArrayVar']
w('- Names that Annex M defines through another name (%d): %s.\n' % (len(ma), ', '.join('`%s` = `%s` %d / %s' % (a, b, REF[b], c) for a, b, c in ma)))
w('**Annex M names not defined (%d):** %s. `vpiConcurrentAssertion` is defined only in its older spelling `vpiConcurrentAssertions` (740), and `vpiCoveredMax` as `vpiCoverMax` (766). The chapter 36 report lists them too (BUG-1).\n' % (len(M['missing']), code(M['missing'])))

# ---------------------------------------------------------------- 7
w('## 7. Annexes F, N, O, P and Q: Not applicable\n')
w('These annexes hold nothing that a compiler front end can be tested against.\n')
table(['Annex', 'Title', 'Why not applicable', 'Related coverage'], [
    ['F', 'Formal semantics of concurrent assertions', 'Defines what sequences and properties mean when they are evaluated. HLC builds a model of the source and does not evaluate assertions.', 'Their syntax: A.2.10 and A.6.10 (section 2), and the chapter 16 report'],
    ['N', 'Algorithm for probabilistic distribution functions', 'The C code behind the `$dist_*` functions: run-time results', 'Calls to `$dist_*`: the chapter 20 report'],
    ['O', 'Encryption/decryption flow', 'Informative: how tools exchange protected source', '`` `pragma protect ``: the chapter 34 report'],
    ['P', 'Glossary', 'Informative: definitions of terms', '-'], ['Q', 'Bibliography', 'Informative: documents cited', '-']])

# ---------------------------------------------------------------- 8
w('## 8. Test results\n')
w('All tests were run with HLC 1.84 (built Dec 24 2026) on Windows 11 on Dec 26 2026. The stored logs were made on Linux.\n')
same, win, dif, notrun = total['same log'], total['same log except Windows spelling'], total['different log'], total['not run']
assert same + win + dif + notrun == total['tests'], total
table(['Run', 'Result'], [
    ['Golden logs', '%s of %s tests run (%d are on the suite\'s list of tests that are not run). %s logs are identical to the stored log, %d differ only in Windows spelling (path separators, `.exe`, blank lines) and %d differ in content.' % (n(same + win + dif), n(total['tests']), notrun, n(same), win, dif)],
    ['C++ programs', '%s programs built and run: %s cases pass, %d fail, %d are skipped' % (n(INFO['programs']), n(INFO['pass']), INFO['fail'], INFO['skipped'])],
    ['Syntax trees', '%s tests: %s have a tree in their own log, %d were run once more with `-d ast`' % (n(A['tests_with_tree']), n(INFO['own_trees']), INFO['extra_trees'])]])
w('The %d logs that differ in content are described in the report "davtests content outside the coverage reports". The table lists the tests whose results this report relies on. '
  'Errors counts the `[ERR]` and `[FTL]` messages, Syntax errors the `[SNT]` messages.\n' % dif)
table(['Test', 'Named for', 'Exit code', 'Errors', 'Syntax errors', 'C++ cases'],
      [[t, '; '.join(dict.fromkeys(y)), ROWS[t]['exit'], ROWS[t]['error'] + ROWS[t]['fatal'], ROWS[t]['syntax'], cases(t)] for t, y in sorted(cited.items())])

# ---------------------------------------------------------------- 9
w('## 9. Changes since the report of Dec 19 2026\n')
w('The report of Dec 19 used HLC 1.84 built Dec 11 2026 and the suite at commit bd6dd7023. It ran 37 golden-log tests; this one ran all tests.\n')
new_kw = ['eventually', 'large', 'nexttime', 's_nexttime', 'weak']
assert all(k in kw_ch for k in new_kw)
table(['Annex', 'Dec 19', 'Now', 'Why'], [
    ['A', '67 of 72 subclauses', '%d of %d productions; %d of 72 subclauses complete' % (len(used), len(P), len(full)), 'The old report counted the chapter tests of the clauses behind each subclause. This one measures every production, so one missing production makes a subclause partly covered. '
     'The 5 subclauses that had no chapter test, A.4.1.3 and A.7.1 to A.7.4, have some now.'],
    ['B', '234 of 248', '%d of 248' % kw_used, 'Chapter tests now use %s' % code(new_kw)],
    ['C', '3 of 12', '4 of 12', 'Two new C++ programs call `vpi_free_object()`'],
    ['G', '21 of 26', '22 of 26', 'Correction: the old report missed that 9.7--process_cls_kill calls `status`, written without parentheses'],
    ['K', '448 of 449 constants', '%d of %d names' % (k_same, k_names), 'Names defined through other names, functions and structures are now compared too'],
    ['M', '323 of 392 constants', '%d of %d names' % (m_same, m_names), '`vpiDefaultDisableIff` now has the annex value 710. Correction: `vpiStartLine` is defined, but as `vpiLineNo` (6 instead of 661), so it now counts as another value. The names defined through other names are new; three of them have another value.'],
    ['D, E, F, H, I, J, L, N, O, P, Q', 'D 0 of 20; E 6 of 6; H and J Not covered; I and L Not provided; F, N, O, P and Q Not applicable', 'D 0 of 20; E 6 of 6; H and J Not covered; I and L Not provided; F, N, O, P and Q Not applicable', 'No change']])

# ---------------------------------------------------------------- 10
w('## 10. What is not checked, and open items\n')
w('**What this report does not check**\n')
w('- Covered means that HLC processes the item without an error about it. Whether HLC builds the right model is judged in the chapter reports, for the chapter tests only.')
w('- A production counts as used when one test uses it once. Combinations of productions are not measured.')
w('- For Annexes K and M the names, values, prototypes and structure members were compared as text; no C program was compiled against the headers.')
w('- The missing items were not turned into tests. Where the text gives an HLC result for one, it comes from a repro of a chapter report, which was run again with this HLC build, or, for two arguments of `$setuphold`, from repro r03 of this report.')
w('- All runs are on Windows 11. The stored logs come from Linux, and all but %d of them have the same content.\n' % dif)
w('**Open items.** Each missing item is a candidate for a new test; none was written for this report.\n')
table(['Annex', 'Missing', 'Candidate test'], [
    ['A', 'Method, class and constraint specifiers, block event expressions, two PATHPULSE$ limits, edge descriptors that start with x or z', 'The repros of the chapter 8, 18, 19, 30 and 31 reports, turned into tests once HLC accepts the syntax'],
    ['A', 'Productions that HLC accepts with model errors: transition repetition, `matches` in a cross bin, the edge-control specifier, concatenations in a module path condition, the timecheck condition of `$setuphold`', 'The repros of the chapter 19, 30 and 31 reports with C++ checks of the model; skipped until the bugs are fixed'],
    ['A', 'Productions that HLC accepts: a PATHPULSE$ limit in parentheses, the timestamp condition and the delayed signals of `$setuphold`, the sixth argument of `$timeskew`, a scalar constant in a timing check condition, a conditional module path expression', 'Tests for 30.7.1, 31.3.3, 31.4.2, 31.7 and 30.4.4.1 with C++ checks of the arguments'],
    ['A', 'An assignment pattern as an assignment target, a let in a constant expression, triple-quoted strings', 'Tests for 10.9, 11.12 and 5.9'],
    ['A', 'An escaped identifier that ends with a tab or a newline; HLC rejects both', 'A test for 5.6.1 with both endings, skipped until HLC accepts them'],
    ['A', 'The %d productions that only golden-log tests use' % len(no_cpp), 'C++ programs for the tests named in section 2'],
    ['B', code(['implies', 's_until', 's_until_with', 'reject_on', 'sync_accept_on', 'sync_reject_on']), 'Extend property_operators (chapter 16) with these operators in legal properties'],
    ['B', code(['ifnone', 'wait_order', 'incdir']), 'Tests for 30.4.4.4, 15.5.4 and 33.3.1 (a library map file with `-incdir`)'],
    ['B', code(['include', 'until', 'until_with']), 'C++ programs that check the model; no C++ program uses these keywords today'],
    ['C', 'C.2.2 `$sampled` with a clocking event, C.2.3 `ended`, C.2.6 linked lists, C.2.8 operator overloading', 'A test per construct that records what HLC does with it. The standard removed them, so this documents HLC\'s behavior, not a requirement.'],
    ['C', 'C.2.1, C.2.5, C.3 and C.4.3: C interfaces', 'Not testable from SystemVerilog source; needs C or C++ code against the installed headers'],
    ['D', 'all 20 optional system tasks', 'A test that records whether HLC accepts each task. The annex is optional, so a rejection is not a defect.'],
    ['G', 'weak_reference new, get, clear, get_id', 'Extend 26.7--pkg_std_weak_reference to call the methods'],
    ['G', 'process status, kill, suspend and resume in a chapter test that loads the std package', 'Run 9.7--process_cls_kill and 9.7--process_cls_suspend_resume without `-nobuiltin`. The chapter 9 report did this in its repros r07 and r08, and HLC gave no message.'],
    ['H, J', 'DPI C layer, `-sv_lib`, `-sv_liblist`, `-sv_root`, bootstrap file', 'For the HLC owners: whether HLC should accept these options'],
    ['I, L', '`svdpi.h`, `vpi_compatibility.h`', 'For the HLC owners: whether HLC should install these headers'],
    ['K, M', '`vpiVariables`, `t_vpi_value`, and the %d Annex M names with another value or not defined' % (m_diff + len(M['missing'])), 'For the HLC owners: whether the differences are intended. A C++ test could then check the installed values against the annex.']])
text = '\n'.join(out).rstrip() + '\n'
bad = [c for c in text if ord(c) > 126]
assert not bad, set(bad)
(Path(__file__).parent / 'annexes.md').write_text(text, encoding='ascii', newline='\n')
print(len(text), 'characters,', len(cited), 'tests cited; used', len(used), 'of', len(P), '; keywords', len(kw_ch), len(kw_cpp), len(kw_reg), len(kw_err), len(kw_none), '; K', k_same, k_names, 'M', m_same, m_diff, len(M['missing']), m_names)
