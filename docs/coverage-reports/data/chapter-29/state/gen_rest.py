import collections
def w(n, s): open(n, "w", encoding="utf-8").write(s)
verdict = ("**Verdict (Windows only).** HLC 1.84 against the chapter 29 suite at `bd6dd7023`: the 1 test program builds. Of 3 cases, **3 PASS, 0 FAIL, 0 SKIPPED, 0 BUILD ERROR, 0 CRASH**. "
"The pass rate says little: the suite has one program, which checks three illegal table entries, and no test of any other rule of the clause. 45 repros of those rules show **12 HLC bugs** (section 4), 0 of them locked in by passing tests, and one test defect (TEST-1: the legal rows and the error count are not checked). "
"Of the 51 requirements of clause 29 (section 1), 1 is supported, 4 partially supported, 9 not supported, 34 not tested and 0 UNVERIFIED; 3 are informative. "
"By subclause (section 5), none of the 16 is Supported, 7 are Partially supported (29.3, 29.3.2, 29.3.4, 29.3.6, 29.6, 29.7 and 29.8), 3 Not supported (29.2, 29.3.3 and 29.3.5), 5 Not tested (29.3.1, 29.4, 29.5, 29.9 and 29.10) and 1 is informative.\n\n"
"The largest gaps: HLC rejects most illegal UDP headers, ports, initial statements and table rows, but it accepts a UDP with two outputs (BUG-1), a sequential UDP without a reg and a combinational UDP with one (BUG-3, BUG-4), an initial value such as `2'b01`, `1'bz` or `5` (BUG-5), `z` in a table entry (BUG-8), `b` or an edge symbol in an output field (BUG-9) and a row with two edge symbols (BUG-10). "
"It misses table conflicts and all-x rows written with `?` (BUG-6, BUG-7, both interpretations) and the wrong number of terminals on an instance (BUG-12, interpretation). It rejects two legal forms of Syntax 29-1 and 29-2: an `extern` UDP with a non-ANSI header (BUG-2) and an array of UDP instances on a vector net (BUG-11). "
"Run-time behaviour (outputs, default x, dominance) is out of scope.\n\n"
"All counts come from `cov.py lint` (section 1 rows of other clauses apart).\n")
w("verdict.md", verdict)

scope = """## Scope and method

Every result in this report comes from a build log, run log, model dump or repro produced on Windows 11 on 2026-12-18; nothing else is reported, and anything not backed by a log is marked UNVERIFIED. Only Windows results are reported. The requirements come from the IEEE 1800-2023 text of Clause 29; the coverage sheet was used for topic names only.

| Item | Value |
|---|---|
| Product under test | HLC 1.84 (`VERSION: 1.84` in the run log), install `D:\\Apotelle\\davtests\\build` |
| Test suite | davtests at commit bd6dd7023 (2026-12-14), folder `hlc/Google/chapter-29`: 1 test program, 3 test cases. origin/master is at 13c9dcbec and changes 4 files of this chapter (it adds the program 29.3--udp-prim-type with its command file, log, test and fixture); they were not built, because they may need a newer HLC, so the report stays on bd6dd7023 |
| Fixtures | `tests/Google/chapter-29`: 1 SystemVerilog file, `29.3.4--illegal-udp-table.sv`, compiled by its test's `.hlc` command file with `-nobuiltin`. It holds two UDPs and no module: the combinational `p1` with three illegal rows and the legal sequential `p2` |
| Standard | IEEE 1800-2023, Clause 29 "User-defined primitives" (pages 860-870) |
| Coverage sheet | A reference for topic names only; it may be out of date |
| Build | CMake + Ninja, clang++ (LLVM), RelWithDebInfo: 1 of 1 programs built, 0 errors |
| Run | The program started directly from its own test folder, HLC `bin` and `lib` on PATH; gtest XML and full console output kept |
| Evidence folder | `D:\\Apotelle\\davtests\\out\\coverage-report\\chapter-29\\` (run snapshot `runs/20261218-193518`, 45 repros in `repro/`, 5 extra runs in `variants/`) |

**Result legend.** PASS, FAIL, BUILD ERROR and CRASH are as gtest and the build report them. SKIPPED = the test called `GTEST_SKIP()`. No chapter 29 case is skipped, and none is gated on an elaborated model.

**Finding labels.**

- BUG-n: a log, model dump or repro shows HLC contradicting IEEE 1800-2023. A BUG marked UNVERIFIED still lacks that log.
- TEST-n: a defect in a test: a wrong expectation, a missing check, or a check that locks in a bug.
- OBS-n: worth knowing, but not an LRM violation.

**How a test works.** The program compiles its fixture with HLC through the fixture's `.hlc` command file, then looks for the error that HLC reports for each illegal table row, by its message text, line and column. The chapter has no other test, so 45 repros, each a minimal `.sv` file, show how HLC handles the rules of UDP headers, ports, tables, initial statements and instances (section 4). The default flow builds the definition model, where HLC holds each UDP with its ports, table entries and initial statement.
"""
w("scope.md", scope)

s2 = """## 2. Test inventory

One row per test program: 1 program, 3 cases, none skipped. **Asserts, in line with the LRM** quotes the fixture lines that hold the rows under test, then names the passing cases. **Asserts against or differently from the LRM** is a case whose expectation contradicts the standard, or a test header that numbers or quotes the standard wrongly. **HLC messages in the run log** quotes every error and warning HLC printed in the 2026-12-18 run for the fixture, with the `$Source01/29.3.4--illegal-udp-table.sv` path cut to line:column; "none" means 0 errors and 0 warnings. The `.hlc` file passes only `-nobuiltin`; the fixture has no module, so there is no timescale warning and no top-module note. **Known issues** points to section 4: BUG = HLC defect, TEST = test defect, OBS = observation. Cases are passed/total.

| Program · cases | Asserts, in line with the LRM | Asserts against or differently from the LRM | HLC messages in the run log | Known issues |
|---|---|---|---|---|
| illegal\\_udp\\_table · 3/3 | Fixture: `29.3.4--illegal-udp-table.sv`, the combinational UDP `p1 (o, a, b)` (lines 19-30) with line 23 `x x : 1 ;`, line 25 `0 1 : 0 ;` after line 24 `0 1 : 1 ;`, and line 26 `0 : 1 ;`; the other rows (lines 24, 27, 28) and the sequential `p2` (lines 31-39) are legal • Cases: ReportsAllXInputsWithoutXOutput (line 23), ReportsConflictingOutput (line 25), ReportsWrongFieldCount (line 26): each looks for the illegal-table-entry error with its row text, line and column | none; the header cites 29.3.4, the clause that states the three rules | `[ERR:CP5979] 23:5: Illegal UDP table entry: x x : 1.` • `[ERR:CP5979] 25:5: Illegal UDP table entry: 0 1 : 0.` • `[ERR:CP5979] 26:5: Illegal UDP table entry: 0 : 1.` | • TEST-1 |
"""
w("s2.md", s2)

s3 = """## 3. Build and run

The 1 program built with 0 errors (ninja, 1 target), and its test executable exited with code 0. Of the 3 cases, 3 PASS, 0 FAIL and 0 SKIPPED. The program is named `illegal_udp_table`, without an IEEE number; it is counted under 29.3.4, the subclause its fixture name and header cite. No program crashed.

| Clause | Programs | Cases | PASS | FAIL | SKIPPED |
|---|---|---|---|---|---|
| 29.3.4 | 1 | 3 | 3 | 0 | 0 |
| **Total** | **1** | **3** | **3** | **0** | **0** |

BUILD ERROR and CRASH are 0 in every row. No passing case locks in a bug: the three cases assert errors that the LRM requires. All 12 bugs concern rules that no program tests. Section 2 names the program with HLC's messages. In the repro messages of this report, the list of expected tokens of a PA5508 syntax error is cut after its first entries where it is very long (section 1 marks each cut).

### Failed tests

None.

### Skipped tests

None. No case calls `GTEST_SKIP()`.
"""
w("s3.md", s3)

bugs = [
("BUG-1", "A UDP with two output declarations is accepted", "29.2",
 "r01: `primitive two_out (o1, o2, a);` with `output o1;` and `output o2;` (line 9). Control: `ctl` (line 1)",
 "29.2: \"Each UDP has exactly one output, which can be in one of three states: 0, 1, or x.\" 29.3.1: \"UDPs have multiple input ports and exactly one output port\"",
 "No message (0 errors, 0 warnings)", "Semantic checks", "No. New should-fail test needed"),
("BUG-2", "An extern UDP declaration with a non-ANSI header is rejected", "29.3",
 "r13: `extern primitive ext_form (o, a);` (line 9). Control: `extern primitive ext_ansi (output o, input a);` (r12 line 9)",
 "Syntax 29-1: `udp_declaration` has the alternatives `extern udp_nonansi_declaration` and `extern udp_ansi_declaration`",
 "`[ERR:CP5978] 9:18: Illegal UDP declaration: ext_form.` The ANSI form has no message", "Semantic checks", "No. New test needed"),
("BUG-3", "A sequential UDP without a reg declaration for its output is accepted", "29.3.2",
 "r17: `seq_noreg (q, clk, d)` with `output q;` and the rows `(01) 0 : ? : 0;` (line 1). Control: the reg forms `output q; reg q;`, `output reg q` and `output reg q = 1'b0` (lines 24, 33, 39)",
 "\"Sequential UDPs shall contain a reg declaration for the output port, either in addition to the output declaration, when the UDP is declared using the first form of a UDP header, or as part of the `output_declaration`.\"",
 "No message for line 1", "Semantic checks", "No. New should-fail test needed"),
("BUG-4", "A combinational UDP with a reg declaration for its output is accepted", "29.3.2",
 "r17: `reg o;` in `comb_reg` (line 9) and `output reg o` in `comb_ansi_reg` (line 18), both with two-field rows",
 "\"Combinational UDPs cannot contain a reg declaration.\"",
 "No message for lines 9 and 18", "Semantic checks", "No. New should-fail test needed"),
("BUG-5", "An initial value other than 1'b0, 1'b1, 1'bx, 1 and 0 is accepted", "29.3.3",
 "r20: `initial q = 2'b01;` (line 26), `initial q = 1'bz;` (line 32) and `initial q = 5;` (line 38). Control: `1'b1`, `0` and `1'bX` (lines 5, 12, 19)",
 "29.3.3: \"The statement that follows shall be an assignment statement that assigns a single-bit literal value to the output port.\" 29.7: \"The procedural assignment statement shall assign one of the following values: 1'b1, 1'b0, 1'bx, 1, 0\"",
 "No message for lines 26, 32 and 38", "Semantic checks", "No. New should-fail test needed"),
("BUG-6", "Conflicting table rows are not reported when one uses ? (interpretation)", "29.3.4",
 "r40: `0 ? : 0;` (line 14) then `0 1 : 1;` (line 15). Control: the conflicting edge rows `(01) 0 : ? : 0;` and `(01) 0 : ? : 1;` (lines 6, 7) are reported, and the same row twice with one output (line 18) is not",
 "\"It shall be illegal to have the same combination of inputs, including edges, specify different output values.\" Interpretation: ? stands for 0, 1 and x (Table 29-1), so `0 ?` and `0 1` specify the combination 0 1 twice, with outputs 0 and 1",
 "No message for line 15. Line 7: `[ERR:CP5979] 7:5: Illegal UDP table entry: (01) 0 : ? : 1.`", "Semantic checks", "No. New should-fail test needed"),
("BUG-7", "An all-? row with output 1 is not reported as an all-x row (interpretation)", "29.3.4",
 "r41: `? ? : 1;` (line 13). Control: `x x : ? : 1;` (line 6) is reported and `x x : x;` (line 17) is not",
 "\"If all input values are specified as x, then the output state shall be specified as x.\" Interpretation: ? includes x, so `? ?` specifies the all-x combination with output 1",
 "No message for line 13. Line 6: `[ERR:CP5979] 6:5: Illegal UDP table entry: x x : ? : 1.`", "Semantic checks", "No. New should-fail test needed"),
("BUG-8", "z in a table entry is accepted", "29.3.5",
 "r25: `z 1 : 1;` (line 14), `0 0 : z;` (line 21) and `1 0 : z : 0;` (line 29)",
 "\"The z value in a table entry is not supported, and it is considered illegal.\"",
 "No message for lines 14, 21 and 29", "Parser; semantic checks", "No. New should-fail test needed"),
("BUG-9", "b and an edge symbol in the output field of a table row are accepted", "29.3.6",
 "r31: `0 : b;` (line 13) and r32: `0 : r;` (line 13). Control: `0 : -;` (r29), `0 : ?;` (r30) and `0 : (01);` (r33), each on line 13, are syntax errors",
 "Syntax 29-1: `combinational_entry ::= level_input_list : output_symbol ;`, where `output_symbol` is 0, 1, x or X; Table 29-1 lists b and the edge symbols as not permitted in the output field",
 "No message for r31 and r32. Controls: `[SNT:PA5508] 13:8: Syntax error: no viable alternative at input 'table\\n    0 : -',`, `[SNT:PA5508] 13:9: Syntax error: mismatched input ';' expecting ':',` and `[SNT:PA5508] 13:8: Syntax error: no viable alternative at input 'table\\n    0 : (',`", "Parser", "No. New should-fail test needed"),
("BUG-10", "A row with two edge symbols, or an edge symbol and a transition, is accepted", "29.6",
 "r27: `r f : 0 : 1;` (line 17) and r28: `(01) r : 0 : 1;` (line 17). Control: r26 `(01) (10) : 0 : 1;` (line 17)",
 "\"Each table entry can have a transition specification on at most one input.\" Syntax 29-1: `edge_input_list ::= { level_symbol } edge_indicator { level_symbol }`",
 "No message for r27 and r28. r26: `[SNT:PA5508] 17:9: Syntax error: mismatched input '(' expecting ':',`, `[ERR:CP5979] 17:5: Illegal UDP table entry: (01) : : .` and `[ERR:CP5979] 17:10: Illegal UDP table entry: (10) : 0 : 1.`", "Parser; semantic checks", "No. New should-fail test needed"),
("BUG-11", "An array of UDP instances on a vector net is rejected", "29.8",
 "r43: `ctl2 i6 [3:0] (ya, a, b);` with `wire [3:0] ya;` (line 18); variants v1 and v2. Control: `and g6 [3:0] (yb, a, b);` (line 20) and variants v4, v5",
 "29.8: \"An optional range may be specified for an array of UDP instances.\" Syntax 29-2: `name_of_instance ::= instance_identifier { unpacked_dimension }`. 29.8: instances are specified \"in the same manner as gates (see 28.3)\"",
 "`[ERR:CP5853] 18:18: Illegal primitive terminal connection: ya,`", "Semantic checks", "No. New test needed"),
("BUG-12", "An instance with too few or too many terminals is accepted (interpretation)", "29.8",
 "r45: `ctl4 i2 (y2, a);` (line 13) and `ctl4 i3 (y3, a, b, a);` (line 14), UDP `ctl4 (o, a, b)`. Control: `ctl4 i1 (y1, a, b);` (line 12)",
 "29.8: \"The terminal connection order is as specified in the UDP definition.\" Interpretation: each terminal matches one port, so an instance has as many terminals as the UDP has ports",
 "No message for lines 13 and 14", "Semantic checks", "No. New should-fail test needed"),
]
s4 = """## 4. Failure analysis

The chapter 29 evidence shows 12 HLC bugs, all found by repros and none locked in by a passing test; the one test passes and asserts rules that HLC meets. None is UNVERIFIED. Three of them (BUG-6, BUG-7, BUG-12) rest on an interpretation, marked in the table and listed in section 7. Bugs are numbered by the clause of the rule each one breaks. TEST-n and OBS-n follow the program order of section 2, then the repros in clause order.

### Bugs in HLC (ready to file as issues)

Each repro is a minimal `.sv` file under `repro/<id>/` in the evidence folder (for example `repro/r17_reg_rules/`), with its `.hlc` file (`-wd . -timescale=1ns/1ns -d db <id>.sv`) and `out/hlc.log`, run as `hlc.exe -wd <dir> -o <dir>/out -f <id>.hlc -nostdout`; line numbers below refer to the `.sv` file. Where a line is marked as the control, HLC handles it correctly, which shows the check exists and only the stated case is missed. PA5508 syntax messages count columns from 0 (OBS-3); all other messages count from 1. The folder `variants/` holds five one-line runs (v1 to v5) for BUG-11, each with its source, log and a line in `summary.txt`. Every bug was seen in HLC's default flow; whether the still-unnamed elaborating option changes any of them is UNVERIFIED.

| ID | Issue title | Clause | Repro | Expected (standard) | Actual (HLC log and model dump) | Component | Covered by a test? |
|---|---|---|---|---|---|---|---|
"""
for b in bugs: s4 += "| " + " | ".join(b) + " |\n"
s4 += """
### Evidence for each bug

BUG-1 to BUG-5, BUG-8, BUG-9 and BUG-10 are shown in full in the table above: each repro's log has no message for the illegal line, except the quoted controls. The three bugs below need a note.

#### BUG-6 and BUG-7: rows written with ?

- Test: illegal\\_udp\\_table reports `0 1 : 0` after `0 1 : 1` and `x x : 1` (lines 25 and 23), both written with literal symbols.
- Evidence: r40 line 15 and r41 line 13; the controls on literal symbols are reported.
- LRM: 29.3.4 and Table 29-1 (? is "Iteration of 0, 1, and x"). The text does not say whether a row with ? counts as "the same combination of inputs" (interpretation) or as "specified as x" (interpretation).
- Component: semantic checks of the UDP table.
- Coverage: no test; a test with `0 ? : 0;` and `0 1 : 1;` would show BUG-6.

#### BUG-11: array of UDP instances

- Evidence: r43 line 18 and variants v1 (`c i [3:0] (ya, a, b);`), v2 (`c i [3:0] (ya, aa, bb);` with 4-bit nets for every terminal), each `[ERR:CP5853] 4:14: Illegal primitive terminal connection: ya,`. Variants v4 and v5 (`and i [3:0] (ya, aa, bb);` and `and i [3:0] (ya, a, b);`) have no message; variant v3 (`c i [3:0] (y, a, b);` with a scalar output) has none either, so the error depends on the vector output net.
- LRM: 29.8 and 28.3.6.
- Component: semantic checks of primitive terminals.
- Coverage: no test.

#### BUG-12: terminal count

- Evidence: r45 lines 13 and 14; the three-terminal instance (line 12) has no message.
- LRM: 29.8 does not say "shall" about the count; the reading is an interpretation. A one-terminal UDP instance is a syntax error by Syntax 29-2 (output terminal, then at least one input terminal), which HLC does not need a check for.
- Component: semantic checks of primitive terminals.
- Coverage: no test.

### Test defects

| ID | Program / case | Defect | Fix |
|---|---|---|---|
| TEST-1 | illegal\\_udp\\_table, all three cases | Each case only looks for one error message. No case checks that the legal rows of `p1` (lines 24, 27, 28) and all of `p2` (lines 31-39) draw no error, or that exactly three errors are reported, so the test would still pass if HLC reported extra errors there, and would not notice a legal row turned illegal | Add a case on the error count (3) and a case that no error is reported at lines 24, 27, 28 and 31-39 |

### Observations

| ID | Program | Observation |
|---|---|---|
| OBS-1 | Repros r03, r04, r06, r13 and r16 | `[ERR:CP5978] 9:11: Illegal UDP declaration: out_last.` and the same message for `io_port`, `vec_out`, `ext_form` and `no_out_decl` name the UDP but not the reason. A UDP whose port b is not declared (r16 line 9) is reported as `[ERR:CP5979] 13:5: Illegal UDP table entry: 0 0 : 0.`, a message about a table entry that is legal on its own |
| OBS-2 | Repros r04, r06, r07, r08, r09, r10 and r26 | A syntax error in a UDP is followed by more messages: 5 or 6 syntax errors, one for nearly every line of a UDP placed in a module, program, interface or package (r07 to r10), a CP5978 after the PA5508 of r04 and r06, and two CP5979 messages for the pieces of the row `(01) (10) : 0 : 1;` of r26, one of them `Illegal UDP table entry: (01) : : .` |
| OBS-3 | Repros r07 to r10, r15, r26 and r39 | PA5508 columns count from 0: `[SNT:PA5508] 10:2:` points at `primitive`, which starts in column 3 of line 10 of r07. CP5978, CP5979, CP5927 and CP5853 count from 1 |
"""
w("s4.md", s4)

s6 = """## 6. What is NOT checked

The behaviours below are HLDB model conventions or out of scope, so no test and no finding treats them as failures.

| Behavior | Where seen | Why it is not a failure |
|---|---|---|
| Run-time behaviour: the value a UDP drives, the default output x for unspecified rows, z inputs treated as x, the order of the input fields in a row, the time of the initial assignment, edge-before-level processing and level-sensitive dominance | The section 1 rows for 29.2, 29.3.4, 29.7, 29.9 and 29.10 that say run-time behaviour | Only a simulator shows them; the tests check HLC's diagnostics |
| The rule that all transitions that do not affect the output be specified (29.6) | Repro r42, `edge_unspec` | The LRM gives unspecified transitions the output x, so no diagnostic is required; HLC reports none |
| How the definition model holds a UDP: its ports, table entries and symbols, and the initial statement | Dumps of r20 and r25 (`UdpDefn`, `TableEntry`, `Initial`) | A model convention; no test and no finding checks the shape |
| How an array of UDP instances is split into instances, and the connection of each terminal | Repro r43, BUG-11 | It needs the elaborated model, whose option is unknown; only the definition-model rejection is reported |
| `[WRN:CP5815] 1:9: Using programs is discouraged "prg", programs are obsoleted by UVM.` | Repro r08 | A warning on the program that holds the illegal UDP, not a clause 29 rule |
| The one-line runs in `variants/` are not counted as repros | `variants/summary.txt` | They narrow BUG-11; the bug has its own repro |
"""
w("s6.md", s6)

s7 = """## 7. Decisions and open items

| Topic | Decision | Effect on this report |
|---|---|---|
| Coverage sheet | A reference for topic names only; it may be out of date | Scope and statuses come from the IEEE 1800-2023 text of clause 29 and the 2026-12-18 run |
| Elaborated model | It comes from an HLC option whose name is still unknown; HLC's default flow builds the definition model only | The elaborated half of the UDP instance rules (terminal connections, instance arrays) is UNVERIFIED; every bug was seen in the default flow |
| Simulation and evaluation | Run-time behaviour and the values a UDP drives are out of scope | The run-time rows of section 1 are Not tested (section 6) |
| Rules no test asserts | A repro decides: Not tested when HLC is right, Not supported or Partially supported when it is wrong | 45 repros (r01 to r45). 48 of the 51 requirements have no program that asserts them, and all 12 bugs are shown by repros |
| Syntax errors | HLC rejecting an illegal UDP with a syntax error counts as a correct rejection | Rows such as 29.3.1 inout ports and 29.7 initial blocks are Not tested, with HLC right |
| Annex A | The grammar of Syntax 29-1 and 29-2 is read as normative where a sentence leaves a rule open | BUG-2, BUG-9, BUG-10 and BUG-11 cite the grammar |
| Clause numbers | The program `illegal_udp_table` carries no number; it is counted under 29.3.4, the subclause its fixture name and header cite | Section 3 and 5 count it there; no clause map is needed |
| Fixtures | The repository is not changed; the fix goes in the TEST table | TEST-1 gives the fix |
| Interpretations | Kept for now, each marked "(interpretation)" and listed below | 3 interpretations |
| Platform | Windows results only, for now | All results come from Windows 11 |

**Inputs needed**

- The name of the HLC option that produces the elaborated model, to check the instance-array and terminal rules of 29.8 and to confirm that it changes none of BUG-1 to BUG-12.
- Confirmation of the three interpretations below, or a different reading.
- Whether the newer fixture and test on origin/master (29.3--udp-prim-type) should be built and added to a refresh, and with which HLC version.

**Interpretations kept for now**

- 29.3.4 says "It shall be illegal to have the same combination of inputs, including edges, specify different output values." This report reads a row with ? as specifying every combination it stands for (0, 1 and x), so `0 ? : 0;` with `0 1 : 1;` (r40 lines 14-15) is BUG-6.
- 29.3.4 says "If all input values are specified as x, then the output state shall be specified as x." This report reads `? ?` as including the all-x combination, so `? ? : 1;` (r41 line 13) is BUG-7.
- 29.8 says "The terminal connection order is as specified in the UDP definition." This report reads it as one terminal for each port, so an instance with too few or too many terminals (r45 lines 13 and 14) is BUG-12.
"""
w("s7.md", s7)
