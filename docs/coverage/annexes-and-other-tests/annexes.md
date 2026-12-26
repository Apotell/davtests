# Annexes A to Q - HLC coverage report

**Verdict.** davtests has no test written for an annex, but its tests already exercise most of what a compiler reads from the annexes. Of the 17 annexes, 1 is covered (E), 6 are partly covered (A, B, C, G, K, M), 3 are not covered (D, H, J), 2 are headers that HLC does not install (I, L) and 5 are not applicable (F, N, O, P, Q). The tests use 720 of the 749 grammar productions of Annex A, 239 of the 248 keywords of Annex B and 22 of the 26 items of the std package. The largest gaps: 29 productions that no test uses (such as the method specifiers `:initial`, `:extends` and `:final`, edge-control specifiers and triple-quoted strings), the 20 optional system tasks of Annex D, and 72 of the 399 names of Annex M that have another value or are missing in the `sv_vpi_user.h` that HLC installs. What HLC gets wrong with the language items is already in the chapter reports, and the sections below name the finding. Two things are new: an escaped identifier that ends with a tab or a newline is a syntax error, and the seventh argument of `$setuphold` gives model errors (both in section 2). The differences in the headers of Annexes K and M are only partly in the chapter 6 and chapter 36 reports (section 6).

## Scope and method

This report lists, for each of the 17 annexes of IEEE 1800-2023, what the davtests suite already exercises and what it does not. No test or fixture was written for it; one small repro (r03) checks two arguments of a timing check. It replaces the report of Dec 19 2026; section 9 lists what changed.

| Item | Value |
| --- | --- |
| Product under test | HLC 1.84, built Dec 24 2026 (`hlc.exe --version`), Windows release |
| Test suite | davtests master at commit 1d60d34fe (Dec 24 2026): 6,497 tests, each a folder under `hlc/` with a `.hlc` command file; 6,495 of them have a stored log and 2,545 a C++ program. One more C++ program, test_CmdArgs.cpp, belongs to no command file, so 2,546 programs are run in all. |
| Runs | All tests and all C++ programs, on Windows 11 on Dec 26 2026 (section 8) |
| Standard | IEEE 1800-2023, Annexes A to Q |

**Terms.** A chapter report is the coverage report of one chapter of the standard, 5 to 40, from the same project. A chapter test is a test in one of the folders `Google/chapter-N`, which exist for the chapters 5 to 31 and 33: 1,639 tests, all but one (24.7--program_exit_outside_program) with a C++ program. A golden-log test has a stored log only: its run compares messages and statistics, and nothing asserts what HLC builds in its model. A C++ program asserts the model case by case: each case passes, fails or is skipped. A case is skipped on purpose when it names something that HLC does not do yet, or that only a simulator can show. Chapter tests are named by their last folder, all other tests by their path under `hlc/`; a path that repeats its last name, such as `Bind/Bind`, is written once. Only the table of section 8 gives full paths.

**Method**

- Annex A: HLC prints the syntax tree it builds with the option `-d ast`, and most of its nodes are named after the productions of Annex A. The trees of 6,458 of the 6,495 tests that run were read. The other 37 print none: 36 CmdArgs tests of command-line errors, and Earlgrey_nexysvideo, whose sources HLC does not find. A production counts as used when a test without a syntax error has a node for it (452 productions), a node that HLC names differently (150), or a production that cannot be written without it (87). 27 more that the tree does not tell apart were found by a search of the sources, and 4 are used only in tests whose syntax errors are on other lines. Which node stands for which production was matched by hand (interpretation). No production of the annex names `array_identifier`, `covergroup_variable_identifier` or `formal_identifier`; they count as used when an identifier of that kind is.
- Annexes B, C, D, E and G: the sources of all tests were searched for each item after HLC's preprocessor had run, so comments, strings and unused macros do not count. An item counts when a test uses it and HLC gives no syntax error in that test and no error about the item.
- Annexes K and M: the names, function prototypes and structures of the annex were compared with the headers HLC installs in `include/hldb`.
- Annexes H and J: all tests were searched for compiled C code and for the command options that load it.

**Statuses.** Covered: every item is used by a test that HLC accepts. Partly covered: some items are. Not covered: none is. Not provided: HLC does not install the header. Not applicable: informative text, run-time semantics, or C code that a compiler does not read. Covered means that HLC processes the item without an error about it. It does not mean that a test asserts what HLC builds for it; the chapter reports judge that.

## 1. Annex summary

One row per annex. Sections 2 to 7 list the items by name.

| Annex | Title | Items | Have | Missing | Status |
| --- | --- | --- | --- | --- | --- |
| A | Formal syntax | 749 productions in 72 subclauses | 720 productions; 61 subclauses are complete | 29 productions, in 11 subclauses | Partly covered |
| B | Keywords | 248 keywords | 239: 224 in tests without an error, 15 only in tests with errors about other things | 9 keywords that no test uses | Partly covered |
| C | Deprecation | 12 constructs | 4: `vpi_free_object()`, `always` in checkers, defparam, procedural assign and deassign | 8: 4 C interfaces and 4 language constructs | Partly covered |
| D | Optional system tasks and system functions | 20 system tasks | none | all 20 | Not covered |
| E | Optional compiler directives | 6 directives | all 6 | none | Covered |
| F | Formal semantics of concurrent assertions | - | - | - | Not applicable |
| G | Std package | 26 items: 25 methods of 4 classes, and the function randomize | 22 | 4: the methods of `weak_reference` | Partly covered |
| H | DPI C layer | C types and functions | none | all: no test compiles C code | Not covered |
| I | svdpi.h | header | - | HLC installs no `svdpi.h` | Not provided |
| J | Inclusion of foreign language code | 3 command options and the bootstrap file | none | all | Not covered |
| K | vpi_user.h | 458 names, 41 functions, 10 structures | 457 names with the annex value, all 41 functions, 9 structures | `vpiVariables`; the structure `t_vpi_value` has other members | Partly covered |
| L | vpi_compatibility.h | header | - | HLC installs no `vpi_compatibility.h` | Not provided |
| M | sv_vpi_user.h | 399 names, 2 structures | 327 names with the annex value, both structures | 57 names with another value, 15 names not defined | Partly covered |
| N | Algorithm for probabilistic distribution functions | - | - | - | Not applicable |
| O | Encryption/decryption flow | - | - | - | Not applicable |
| P | Glossary | - | - | - | Not applicable |
| Q | Bibliography | - | - | - | Not applicable |

## 2. Annex A: Formal syntax

Annex A is the grammar of the language: 749 productions in 72 subclauses (14 more subclauses hold none: 13 are headings, and A.10 holds the footnotes). The tests use 720 productions, so 61 subclauses are covered and 11 partly. 711 of the used productions occur in a test with a C++ program, and 631 in a chapter test. The columns Tests, C++ programs and Chapter tests count the tests without a syntax error that use at least one production of the subclause.

| Subclause | Title | Defined in (interpretation) | Productions used | Tests | C++ programs | Chapter tests | Status |
| --- | --- | --- | --- | --- | --- | --- | --- |
| A.1.1 | Library source text | 33.3 | 4 of 4 | 4 | 3 | 2 | Covered |
| A.1.2 | SystemVerilog source text | 23.2, 24.3, 25.3, 26.2, 8.3, 17.2 | 17 of 17 | 6,102 | 2,362 | 1,508 | Covered |
| A.1.3 | Module parameters and ports | 23.2.1, 23.2.2, 6.20.1 | 13 of 13 | 4,563 | 1,610 | 1,078 | Covered |
| A.1.4 | Module items | 23.2.4, 23.10, 23.11, 27 | 14 of 14 | 5,449 | 1,914 | 1,286 | Covered |
| A.1.5 | Configuration source text | 33.4 | 9 of 9 | 2 | 1 | 1 | Covered |
| A.1.6 | Interface items | 25 | 4 of 4 | 316 | 222 | 172 | Covered |
| A.1.7 | Program items | 24 | 3 of 3 | 84 | 73 | 62 | Covered |
| A.1.8 | Checker items | 17 | 6 of 6 | 26 | 15 | 9 | Covered |
| A.1.9 | Class items | 8 | 15 of 15 | 460 | 402 | 270 | Covered |
| A.1.10 | Constraints | 18.5 | 15 of 15 | 340 | 260 | 198 | Covered |
| A.1.11 | Package items | 26 | 4 of 4 | 5,112 | 1,930 | 1,224 | Covered |
| A.2.1.1 | Module parameter declarations | 6.20 | 4 of 4 | 1,516 | 488 | 222 | Covered |
| A.2.1.2 | Port declarations | 23.2.2 | 5 of 5 | 1,931 | 254 | 126 | Covered |
| A.2.1.3 | Type declarations | 6.6.7, 6.7, 6.8, 6.18, 26.3 | 10 of 10 | 4,705 | 1,712 | 1,174 | Covered |
| A.2.2.1 | Net and variable types | 6.6 to 6.19, 7.2, 7.3 | 26 of 26 | 5,680 | 2,090 | 1,351 | Covered |
| A.2.2.2 | Strengths | 6.3.2, 10.3.4, 28.11 | 4 of 4 | 331 | 62 | 57 | Covered |
| A.2.2.3 | Delays | 10.3.3, 28.16 | 3 of 3 | 1,496 | 349 | 215 | Covered |
| A.2.3 | Declaration lists | 6.8 | 13 of 13 | 3,537 | 1,014 | 563 | Covered |
| A.2.4 | Declaration assignments | 6.8, 10.5, 30.7.1 | 8 of 12 | 4,924 | 1,785 | 1,187 | Partly covered |
| A.2.5 | Declaration ranges | 7.4 | 6 of 6 | 3,489 | 974 | 565 | Covered |
| A.2.6 | Function declarations | 13.4, 35.5 | 10 of 10 | 749 | 399 | 246 | Covered |
| A.2.7 | Task declarations | 13.3, 8.20 | 8 of 11 | 950 | 492 | 317 | Partly covered |
| A.2.8 | Block item declarations | 9.3, 13.3, 13.4 | 1 of 1 | 529 | 269 | 206 | Covered |
| A.2.9 | Interface declarations | 25.5 | 9 of 9 | 179 | 122 | 92 | Covered |
| A.2.10 | Assertion declarations | 16.8, 16.12 | 40 of 40 | 180 | 122 | 73 | Covered |
| A.2.11 | Covergroup declarations | 19 | 29 of 33 | 15 | 10 | 4 | Partly covered |
| A.2.12 | Let declarations | 11.12 | 8 of 8 | 10 | 8 | 4 | Covered |
| A.3.1 | Primitive instantiation and instances | 28 | 9 of 9 | 434 | 115 | 102 | Covered |
| A.3.2 | Primitive strengths | 28 | 2 of 2 | 5 | 5 | 5 | Covered |
| A.3.3 | Primitive terminals | 28 | 6 of 6 | 459 | 121 | 104 | Covered |
| A.3.4 | Primitive gate and switch types | 28 | 7 of 7 | 415 | 111 | 98 | Covered |
| A.4.1.1 | Module instantiation | 23.3 | 10 of 10 | 2,387 | 747 | 443 | Covered |
| A.4.1.2 | Interface instantiation | 25.3 | 1 of 1 | 304 | 215 | 177 | Covered |
| A.4.1.3 | Program instantiation | 24.3 | 1 of 1 | 28 | 22 | 15 | Covered |
| A.4.1.4 | Checker instantiation | 17.3 | 4 of 4 | 21 | 11 | 6 | Covered |
| A.4.2 | Generated instantiation | 27 | 10 of 10 | 480 | 200 | 84 | Covered |
| A.5.1 | UDP declaration | 29 | 3 of 3 | 117 | 12 | 7 | Covered |
| A.5.2 | UDP ports | 29 | 6 of 6 | 117 | 12 | 7 | Covered |
| A.5.3 | UDP body | 29 | 16 of 16 | 117 | 12 | 7 | Covered |
| A.5.4 | UDP instantiation | 29 | 2 of 2 | 68 | 11 | 6 | Covered |
| A.6.1 | Continuous assignment and net alias statements | 10.3, 10.11 | 5 of 5 | 2,104 | 500 | 251 | Covered |
| A.6.2 | Procedural blocks and assignments | 9.2, 10.4, 10.6 | 10 of 10 | 3,819 | 1,153 | 802 | Covered |
| A.6.3 | Parallel and sequential blocks | 9.3 | 4 of 4 | 3,409 | 906 | 592 | Covered |
| A.6.4 | Statements | 12 | 5 of 5 | 3,929 | 1,232 | 853 | Covered |
| A.6.5 | Timing control statements | 9.4 | 11 of 11 | 2,763 | 609 | 359 | Covered |
| A.6.6 | Conditional statements | 12.4 | 5 of 5 | 2,481 | 335 | 177 | Covered |
| A.6.7 | Case statements | 12.5 | 11 of 11 | 687 | 189 | 134 | Covered |
| A.6.7.1 | Patterns | 12.6, 10.9 | 8 of 10 | 325 | 211 | 142 | Partly covered |
| A.6.8 | Looping statements | 12.7 | 6 of 6 | 1,021 | 275 | 154 | Covered |
| A.6.9 | Subroutine call statements | 13.5 | 1 of 1 | 2,700 | 706 | 524 | Covered |
| A.6.10 | Assertion statements | 16.3, 16.14 | 12 of 12 | 240 | 130 | 78 | Covered |
| A.6.11 | Clocking block | 14 | 11 of 11 | 57 | 33 | 21 | Covered |
| A.6.12 | Randsequence | 18.17 | 12 of 12 | 24 | 24 | 24 | Covered |
| A.7.1 | Specify block declaration | 30.3 | 4 of 4 | 157 | 19 | 9 | Covered |
| A.7.2 | Specify path declarations | 30.4 | 11 of 11 | 148 | 16 | 8 | Covered |
| A.7.3 | Specify block terminals | 30.4 | 6 of 6 | 151 | 19 | 9 | Covered |
| A.7.4 | Specify path delays | 30.5, 30.7 | 19 of 19 | 148 | 16 | 8 | Covered |
| A.7.5.1 | System timing check commands | 31 | 13 of 13 | 13 | 8 | 4 | Covered |
| A.7.5.2 | System timing check command arguments | 31 | 9 of 14 | 13 | 8 | 4 | Partly covered |
| A.7.5.3 | System timing check event definitions | 31 | 7 of 11 | 13 | 8 | 4 | Partly covered |
| A.8.1 | Concatenations | 11.4.12, 30.4.4 | 11 of 13 | 1,008 | 277 | 185 | Partly covered |
| A.8.2 | Subroutine calls | 13.5 | 15 of 15 | 3,852 | 1,126 | 731 | Covered |
| A.8.3 | Expressions | 11, 30.4.4 | 19 of 20 | 5,609 | 2,008 | 1,306 | Partly covered |
| A.8.4 | Primaries | 11, 6.24 | 15 of 16 | 5,738 | 2,054 | 1,346 | Partly covered |
| A.8.5 | Expression left-side values | 10 | 3 of 3 | 4,276 | 1,210 | 759 | Covered |
| A.8.6 | Operators | 11.3, 11.4 | 5 of 5 | 3,496 | 889 | 462 | Covered |
| A.8.7 | Numbers | 5.7 | 26 of 26 | 5,013 | 1,651 | 1,041 | Covered |
| A.8.8 | Strings | 5.9 | 4 of 6 | 2,660 | 646 | 478 | Partly covered |
| A.9.1 | Attributes | 5.12 | 3 of 3 | 138 | 31 | 9 | Covered |
| A.9.2 | Comments | 5.4 | 4 of 4 | 5,248 | 2,076 | 1,508 | Covered |
| A.9.3 | Identifiers | 5.6 | 79 of 80 | 6,045 | 2,311 | 1,489 | Partly covered |
| A.9.4 | White space | 5.3 | 1 of 1 | 6,102 | 2,362 | 1,508 | Covered |

### The 29 productions no test uses

24 of them have already been tried in small repros, which were run again with this HLC build. The column HLC result says what HLC does with each one there, and names the report that has the finding. "Model errors" are the messages `[ERR:DV4811] 1:1: Design model has 1 orphan object(s).` and `[ERR:DV4812] Design model has 3 weakly referenced object(s).` (the numbers vary): HLC accepts the source and then reports these errors about the model it built.

| Subclause | Productions | Example and clause | HLC result |
| --- | --- | --- | --- |
| A.2.4 | `pulse_control_specparam`, `reject_limit_value`, `error_limit_value`, `limit_value` | `specparam PATHPULSE$ = (2, 9);` (30.7.1) | One limit in parentheses gets no message; two limits are a syntax error (chapter 30, BUG-14) |
| A.2.7 | `dynamic_override_specifiers`, `initial_or_extends_specifier`, `final_specifier` | `function :extends void f();` (8.20), `constraint :final c { a < 5; }` (18.5.2) | Syntax errors (chapter 8, BUG-1; chapter 18, BUG-4) |
| A.2.11 | `block_event_expression`, `hierarchical_btf_identifier` | `covergroup cg @@(begin t);` (19.3) | Syntax error (chapter 19, BUG-1) |
| A.2.11 | `repeat_range` | `bins b = (3 [*3]);` (19.5.2) | Accepted with model errors (chapter 19, BUG-16) |
| A.2.11 | `integer_covergroup_expression` | `bins b = x1 with (cpa == cpb) matches 2;` (19.6.1.2) | Accepted with model errors (chapter 19, BUG-22) |
| A.6.7.1 | `assignment_pattern_net_lvalue`, `assignment_pattern_variable_lvalue` | `'{a, b, c} = d;` (10.9) | Not tried; the chapter 10 report lists the rule as Not tested |
| A.7.5.2 | `timestamp_condition` | `$setuphold(posedge clk, d, 1, 1, n, en);`: the sixth argument (31.3.3) | Accepted, no message (repro r03 of this report) |
| A.7.5.2 | `timecheck_condition` | `$setuphold(posedge clk, d, 1, 1, n, en, en);`: the seventh argument (31.3.3) | Accepted with model errors (repro r03 of this report), and the model does not keep the argument (chapter 31, BUG-3). The chapter 31 report records no message for a call with this argument; its repro (r11) does give these model errors, but they do not name the line of the call |
| A.7.5.2 | `delayed_reference`, `delayed_data` | `$setuphold(posedge clk, d, 1, 1, n, , , dclk, dd);`: the last two arguments (31.9) | No message, but the model does not keep the arguments (chapter 31, BUG-3), and HLC does not declare the delayed signals (chapter 31, BUG-12) |
| A.7.5.2 | `remain_active_flag` | `$timeskew(posedge clk, d, 1, n, 1, 1);` (31.4.2) | Accepted, no message (chapter 31, section 1) |
| A.7.5.3 | `edge_control_specifier`, `edge_descriptor`, `zero_or_one` | `$setup(d, edge [01, 0x] clk, 1);` (31.5) | Accepted with model errors, and the edge is lost (chapter 31, BUG-9); descriptors that start with x or z are syntax errors (chapter 31, BUG-7) |
| A.7.5.3 | `scalar_constant` | `$setup(d, posedge clk &&& (en == 1'b1), 1);` (31.7) | Accepted, no message (chapter 31, section 1) |
| A.8.1 | `module_path_concatenation`, `module_path_multiple_concatenation` | `if ({a, b} == 2'b10) (d *> q) = 2;` (30.4.4.1) | Accepted with model errors (chapter 30, BUG-4) |
| A.8.3 | `module_path_conditional_expression` | `if (a ? b : c) (d => q) = 2;` (30.4.4.1) | Accepted, no message about it (chapter 30, section 1) |
| A.9.3 | `terminal_identifier` | the names `dclk` and `dd` in `$setuphold(posedge clk, d, 1, 1, n, , , dclk, dd);`; no other production uses it (31.9) | No message, but HLC does not declare the delayed signals (chapter 31, BUG-12) |
| A.8.4 | `constant_let_expression` | a let in a constant expression, such as `localparam p = max(3, 4);` (11.12) | Not tried |
| A.8.8 | `triple_quoted_string`, `triple_quoted_string_item` | `$display("""a "quoted" text""");` (5.9) | Not tried; the chapter 5 report lists the rule as Not tested |

Two near misses: 129 tests of XilinxUnisimLibrary set `PATHPULSE$ = 0`, but without the parentheses of the production, so it is an ordinary specparam (the chapter 30 report, OBS-1, covers this form). ErrorCatalog/chapter-10/10--error_rules writes `'{x:a, y:b} = s;`, which is not a legal target, and HLC reports a syntax error for it.

**A new finding on a production that the tests do use.** An `escaped_identifier` (A.9.3) ends with `white_space`, which can be a space, a tab, a newline or a form feed (A.9.4). HLC accepts only a space there and reports a syntax error for the others. The report "davtests content outside the coverage reports" has the finding with a repro (r05). It also shows that HLC does not accept a form feed anywhere (r10).

### The 9 productions that no C++ program uses

These productions occur only in golden-log tests, so nothing asserts the model that HLC builds for them.

| Subclause | Production | Example and clause | Tests | For example |
| --- | --- | --- | --- | --- |
| A.1.1 | `include_statement` | `include lib_1.map;` in a library map file (33.3.2) | 1 | UnitLibrary |
| A.1.4 | `finish_number` | `$fatal(1, ...)` outside any procedure (20.10.1) | 3 | black-parrot/bp_top/syn/BlackParrot |
| A.2.6 | `dpi_task_import_property` | `import "DPI-C" context task ...` (35.5.4) | 2 | Context |
| A.2.6 | `dpi_task_proto` | `import "DPI-C" task ...` (35.5.4) | 3 | TaskProto |
| A.2.11 | `cross_set_expression` | `bins one = myFunc1(cg_lim);` in a cross (19.6.1.4) | 1 | CrossFunc |
| A.5.3 | `udp_initial_statement` | `initial q = 1'b1;` in a primitive (29.7) | 2 | Udp |
| A.5.3 | `init_val` | the value `1'b1` of that statement (29.7) | 2 | Udp |
| A.5.3 | `edge_symbol` | `r`, `f`, `p`, `n` or `*` in a table of a primitive (29.6) | 53 | Sky130Udp/udp_dff_p/sky130_fd_sc_hd__udp_dff_p |
| A.9.3 | `c_identifier` | the C name in `export "DPI-C" name = task t;` (35.8) | 5 | Verilator/t_dpi_2exp_bad |

The 4 productions used only next to syntax errors are `incomplete_class_scoped_type`, `type_identifier_or_class_type`, `set_covergroup_expression`, `module_path_mintypmax_expression`. HLC gives no message on their lines: `typedef r20_c::T r20_ct;` in ErrorCatalog/chapter-6/6--error_rules; `bins s[] = r696_a;` in ErrorCatalog/chapter-19/19--error_rules; `if (!S0 && !(S10 || S11) && CLR) ... in xl.v` in TestMacros.

## 3. Annexes B and C: Keywords and deprecation

### Annex B: Keywords

Table B.1 lists 248 keywords. The tests use 239 of them; 9 are used by no test. That a keyword cannot name an object is checked for one keyword by the chapter 5 test keyword_as_identifier (1 case, passes). The keyword sets of older standards (`` `begin_keywords ``) are in the chapter 22 report.

**In chapter tests without an error (206):** `alias`, `always`, `always_comb`, `always_ff`, `always_latch`, `and`, `assert`, `assign`, `assume`, `automatic`, `before`, `begin`, `bit`, `break`, `buf`, `bufif0`, `bufif1`, `byte`, `case`, `casex`, `casez`, `chandle`, `checker`, `class`, `clocking`, `cmos`, `const`, `constraint`, `continue`, `cover`, `covergroup`, `coverpoint`, `deassign`, `default`, `defparam`, `disable`, `dist`, `edge`, `else`, `end`, `endcase`, `endchecker`, `endclass`, `endclocking`, `endfunction`, `endgenerate`, `endgroup`, `endinterface`, `endmodule`, `endpackage`, `endprimitive`, `endprogram`, `endproperty`, `endsequence`, `endspecify`, `endtable`, `endtask`, `enum`, `event`, `eventually`, `expect`, `export`, `extends`, `extern`, `final`, `for`, `force`, `foreach`, `forever`, `fork`, `forkjoin`, `function`, `generate`, `genvar`, `global`, `highz0`, `highz1`, `if`, `iff`, `implements`, `import`, `initial`, `inout`, `input`, `inside`, `int`, `integer`, `interconnect`, `interface`, `join`, `join_any`, `join_none`, `large`, `let`, `local`, `localparam`, `logic`, `longint`, `macromodule`, `matches`, `medium`, `modport`, `module`, `nand`, `negedge`, `nettype`, `new`, `nexttime`, `nmos`, `nor`, `not`, `notif0`, `notif1`, `null`, `or`, `output`, `package`, `packed`, `parameter`, `pmos`, `posedge`, `primitive`, `priority`, `program`, `property`, `protected`, `pull0`, `pull1`, `pulldown`, `pullup`, `pure`, `rand`, `randc`, `randcase`, `randsequence`, `rcmos`, `real`, `realtime`, `ref`, `reg`, `release`, `repeat`, `return`, `rnmos`, `rpmos`, `rtran`, `rtranif0`, `rtranif1`, `s_always`, `s_eventually`, `s_nexttime`, `scalared`, `sequence`, `shortreal`, `signed`, `small`, `soft`, `solve`, `specify`, `specparam`, `static`, `string`, `strong`, `strong0`, `strong1`, `struct`, `super`, `supply0`, `supply1`, `table`, `tagged`, `task`, `this`, `time`, `timeprecision`, `timeunit`, `tran`, `tranif0`, `tranif1`, `tri`, `tri0`, `tri1`, `triand`, `trior`, `trireg`, `type`, `typedef`, `union`, `unique`, `unique0`, `unsigned`, `uwire`, `var`, `vectored`, `virtual`, `void`, `wait`, `wand`, `weak`, `weak0`, `weak1`, `wire`, `with`, `wor`, `xnor`, `xor`.

**In other C++ programs without an error (16):**

| Keywords | C++ program | Cases |
| --- | --- | --- |
| `bind` | Bind | 27 cases, all pass |
| `bins`, `binsof`, `ignore_bins`, `illegal_bins`, `wildcard` | CovergroupDecl | 66 cases, all pass |
| `context` | PackageDpi | 21 cases pass, 1 skipped |
| `cross` | ErrorCatalog/chapter-19/19--covergroup_methods | 11 cases pass, 1 skipped |
| `first_match` | Sequence/sequence9 | 19 cases, all pass |
| `intersect` | Sequence/sequence7 | 17 cases, all pass |
| `restrict`, `untyped` | CheckerDecl | 68 cases, all pass |
| `shortint` | SizeQueries | 30 cases, all pass |
| `throughout` | Sequence/sequence10 | 21 cases, all pass |
| `while` | EvalFuncCont | 9 cases, all pass |
| `within` | Sequence/sequence11 | 27 cases, all pass |

**In golden-log tests without an error (2):** `do` in 15 tests, for example Verilator/t_inside, and `until` in Yosys/sva/sva_range.sv and YosysTestSuite/sva/sva_range. `do` is also in the C++ programs 12.7.5--dowhile and DoWhile, whose errors are about other lines.

**Only in tests with errors (15).** HLC reports no syntax error in these tests, so it accepts the keywords. The errors are about other lines, or about a rule that the test breaks on purpose:

| Keywords | Test | Errors in the test | What the errors are about |
| --- | --- | --- | --- |
| `cell`, `config`, `design`, `endconfig`, `instance`, `liblist`, `library`, `use` | illegal_config (2 cases, all pass) | 2 | Two rules for `cell` and `instance` clauses, broken on purpose, such as `[ERR:LB1720] ... Instance path in configuration "other.u1" must start at one of its top-level cells.` |
| `cell`, `config`, `design`, `endconfig`, `include`, `instance`, `liblist`, `library`, `use` | UnitLibrary (no C++ program) | 5 | Instance paths in `instance` clauses, a configuration that is not defined, and a module defined twice |
| `config`, `design`, `endconfig`, `liblist`, `library` | LibraryIntercon (10 cases pass, 6 skipped) | 4 | Packed arrays and the width of an interconnect net, in the design files |
| `library` | file_in_two_libraries (1 case, passes) | 1 | A file that belongs to two libraries, on purpose |
| `noshowcancelled`, `pulsestyle_ondetect`, `pulsestyle_onevent`, `showcancelled` | SpecifyBlock (26 cases, all pass) | 79 | The terminals, which the test does not declare, such as `[ERR:CP3030] ... "out12" is not declared.` |
| `accept_on` | CheckerInst (no C++ program) | 1 | The checker, which is used before its declaration |
| `accept_on` | illegal_sequence_property_local_variable (9 cases, all pass) | 9 | Three illegal sequences, two illegal properties and three illegal uses of assertion local variables, all on purpose, and the data type of the port `data`. One of the three uses is in an `accept_on` condition |
| `until_with` | YosysTests/verific (no C++ program) | 77 | 61 of them: several of its files define the same module |

**In no test (9).** The chapter reports have tried 8 of the 9 in repros, which were run again with this HLC build:

| Keywords | Clause | HLC result |
| --- | --- | --- |
| `implies`, `s_until`, `s_until_with`, `reject_on`, `sync_accept_on`, `sync_reject_on` | 16.12.8, 16.12.12, 16.12.14 | Accepted, no message (chapter 16, section 1) |
| `ifnone` | 30.4.4.4 | Accepted, no error (chapter 30, section 1); two rules about it are not checked (chapter 30, BUG-7 and BUG-8) |
| `wait_order` | 15.5.4 | Accepted with model errors, and its action and else statements are lost (chapter 15, BUG-4) |
| `incdir` | 33.3.1 | Not tried |

### Annex C: Deprecation

C.2 lists constructs that were removed from the standard, C.3 a deprecated way for C code to reach packed data, which H.14 still describes, and C.4 constructs that may be removed later. The tests use 4 of the 12.

| Subclause | Construct | Tests and HLC result | Status |
| --- | --- | --- | --- |
| C.2.1 | PLI TF and ACC routine libraries | none: C files under `tests/Icarus/vpi` (7), under `tests/black-parrot-2024` (1) and in the bundled UVM libraries use such routines, but no test compiles C code | Not covered |
| C.2.2 | `$sampled` with a clocking event argument | none | Not covered |
| C.2.3 | `ended` sequence method | none | Not covered |
| C.2.4 | `vpi_free_object()` | The C++ programs of VpiWalks/VpiWalksScr1 (3 cases, all pass) and VpiWalks/VpiWalksUVM (3 cases, all pass) release every handle with it | Covered |
| C.2.5 | Data read API | none | Not covered |
| C.2.6 | Linked lists | none | Not covered |
| C.2.7 | `always` statement in checkers | CheckerDecl (68 cases, all pass). HLC accepts the construct without a message. | Covered |
| C.2.8 | Operator overloading | none | Not covered |
| C.3 | Accellera SystemVerilog 3.1a-compatible access to packed data | none: no test uses this C interface | Not covered |
| C.4.1 | Defparam statements | 33 tests, 24 of them without an error; for example DefParamFromParam (18 cases, all pass) and 25.8--if_param_kinds (6 cases, all pass) | Covered |
| C.4.2 | Procedural assign and deassign statements | 70 tests use a procedural `assign` and 46 use `deassign`, 64 and 46 of them without an error; for example 10.6.1--assign-deassign (12 cases pass, 1 skipped) | Covered |
| C.4.3 | VPI definitions (`vpiMemory` and `vpiMemoryWord` as object types, `vpiArray`, `vpiValid`, `vpiInterfaceDecl`) | none: the installed headers define all five names, but no C++ program uses them | Not covered |

## 4. Annexes D and E: Optional system tasks and compiler directives

Both annexes are informative: a tool may provide these tasks and directives but need not. A test that uses one shows whether HLC accepts it; HLC rejecting one is not a defect.

### Annex D: Optional system tasks and system functions

No test uses any of the 20 tasks, so none is covered.

| Subclause | System tasks and functions | Tests | Status |
| --- | --- | --- | --- |
| D.2 | `$countdrivers` | none | Not covered |
| D.3 | `$getpattern` | none | Not covered |
| D.4 | `$input` | none | Not covered |
| D.5 | `$key`, `$nokey` | none | Not covered |
| D.6 | `$list` | none | Not covered |
| D.7 | `$log`, `$nolog` | none | Not covered |
| D.8 | `$reset`, `$reset_count`, `$reset_value` | none | Not covered |
| D.9 | `$save`, `$restart`, `$incsave` | none | Not covered |
| D.10 | `$scale` | none | Not covered |
| D.11 | `$scope` | none | Not covered |
| D.12 | `$showscopes` | none | Not covered |
| D.13 | `$showvars` | none | Not covered |
| D.14 | `$sreadmemb`, `$sreadmemh` | none | Not covered |

### Annex E: Optional compiler directives

CompilerDirectiveDefaults uses all 6 directives without an error. Its C++ program (14 cases, all pass) checks that each directive is recorded in source order and that HLC keeps the values of `` `default_decay_time `` (100) and `` `default_trireg_strength `` (30). Some of the directives are also in Verilator/t_pp_pragmas and TestMacros, whose errors are about other lines. No chapter test uses them.

| Subclause | Directive | Tests that use it | Status |
| --- | --- | --- | --- |
| E.2 | `` `default_decay_time `` | 2 | Covered |
| E.3 | `` `default_trireg_strength `` | 1 | Covered |
| E.4 | `` `delay_mode_distributed `` | 2 | Covered |
| E.5 | `` `delay_mode_path `` | 3 | Covered |
| E.6 | `` `delay_mode_unit `` | 2 | Covered |
| E.7 | `` `delay_mode_zero `` | 2 | Covered |

## 5. Annex G: Std package

Annex G lists the built-in package `std`: the classes semaphore, mailbox, process and weak_reference, and the function randomize. An item counts when a test calls it and HLC resolves the call. 22 of the 26 items are covered; the 4 methods of weak_reference are called by no test. How HLC models the classes is judged in the chapter 9, 15, 18 and 26 reports.

| Subclause | Class or function: methods | Tests and HLC result | Status |
| --- | --- | --- | --- |
| G.3 | semaphore: new, put, get, try_get | ErrorCatalog/chapter-15/15--builtin_class_methods (9 cases, all pass) calls all four | Covered |
| G.4 | mailbox: new, num, put, try_put, get, try_get, peek, try_peek | 15.4--mailbox-blocking (10 cases, all pass) and 15.4--mailbox-non-blocking (10 cases, all pass) call seven of them; ErrorCatalog/chapter-15/15--builtin_class_methods calls try_peek | Covered |
| G.5 | randomize (`std::randomize`) | 26.7--pkg_std_randomize_call (3 cases, all pass), 18.12--randomization-of-scope-variables_1 (3 cases, all pass) and 18.12.1--adding-constraints-to-scope-variables_1 (3 cases, all pass) | Covered |
| G.6 | process: self, await | 9.7--process_cls_await (26 cases, all pass) | Covered |
| G.6 | process: srandom, get_randstate, set_randstate | ErrorCatalog/chapter-9/9.7--process_randstate (8 cases, all pass) | Covered |
| G.6 | process: status, kill | 9.7--process_cls_kill (4 cases pass, 1 skipped) and 9.7--process_cls_suspend_resume (4 cases pass, 1 skipped) call them, but run HLC with `-nobuiltin`, which leaves out the std package, so HLC reports `[WRN:DV4830] ... Cannot resolve "kill".` In the UVM library, which many tests load with the std package (for example 18.10--dynamic-constraint-modification_0, 4 cases, all pass), HLC resolves the same calls. | Covered |
| G.6 | process: suspend, resume | 9.7--process_cls_suspend_resume calls them, also with `-nobuiltin`. In the OVM library (BuildOVMPkg, 4 cases, all pass), HLC resolves the same calls. | Covered |
| G.7 | weak_reference: new, get, clear, get_id | 26.7--pkg_std_weak_reference (3 cases, all pass) declares the class but calls none of its methods | Not covered |

## 6. Annexes H to M: DPI and VPI

These annexes define C interfaces: the C side of DPI (H, I), the loading of foreign code (J) and the VPI header files (K, L, M). The tests compile SystemVerilog and check HLC's model from C++; none of them checks C code against these annexes.

| Annex | What HLC and the tests have | What is missing | Status |
| --- | --- | --- | --- |
| H, DPI C layer | Nothing: no test compiles C code. 63 source files under `tests` include `svdpi.h`, but no test uses them. The SystemVerilog side of DPI (import and export declarations) is in the chapter 35 report. | all | Not covered |
| I, svdpi.h | HLC installs no `svdpi.h` | the header | Not provided |
| J, Inclusion of foreign language code | No command file uses `-sv_lib`, `-sv_liblist` or `-sv_root`, and no test has a bootstrap file | all | Not covered |
| K, vpi_user.h | Installed as `hldb/vpi_user.h`. 457 of its 458 names have the annex value; all 41 functions have the annex prototype; 9 of the 10 structures have the annex members. | `vpiVariables` is not defined (HLC defines `vpiVariable` as 100 instead). In `t_vpi_value` the member `integer` has 64 bits instead of 32, and there is one more member, `uint`. The guard macros of the header are not counted as names; HLC's header defines `VPI_VECVAL` but not `VPI_TIME` (chapter 36, BUG-1). | Partly covered |
| L, vpi_compatibility.h | HLC installs no `vpi_compatibility.h` (chapter 36, BUG-3) | the header | Not provided |
| M, sv_vpi_user.h | Installed as `hldb/sv_vpi_user.h`. 327 of its 399 names have the annex value; both structures have the annex members. | 57 names have another value and 15 are not defined (lists below) | Partly covered |

**Annex M names with another value (57),** as annex value / installed value. The chapter 6 report noted the same kind of difference (OBS-25), and the chapter 36 report has the 3 names of the last bullet (BUG-1). 9 of the names stand only in `hldb/hldb_vpi_user.h`, a header of HLC that includes `sv_vpi_user.h`: `vpiVarBit`, `vpiLogicVar`, `vpiArrayVar`, `vpiInterfaceTypespec`, `vpiSoftDisable`, `vpiStartLine`, `vpiEndLine`, `vpiEndColumn`, `vpiIsModPort`. An application that is compiled against the header of the standard would read other numbers for these (interpretation).

- Operators (43): `vpiAcceptOnOp` 83 / 53, `vpiRejectOnOp` 84 / 54, `vpiSyncAcceptOnOp` 85 / 55, `vpiSyncRejectOnOp` 86 / 56, `vpiOverlapFollowedByOp` 87 / 57, `vpiNonOverlapFollowedByOp` 88 / 58, `vpiNexttimeOp` 89 / 59, `vpiAlwaysOp` 90 / 60, `vpiEventuallyOp` 91 / 61, `vpiUntilOp` 92 / 62, `vpiUntilWithOp` 93 / 63, `vpiUnaryCycleDelayOp` 53 / 70, `vpiCycleDelayOp` 54 / 71, `vpiIntersectOp` 55 / 72, `vpiFirstMatchOp` 56 / 73, `vpiThroughoutOp` 57 / 74, `vpiWithinOp` 58 / 75, `vpiRepeatOp` 59 / 76, `vpiConsecutiveRepeatOp` 60 / 77, `vpiGotoRepeatOp` 61 / 78, `vpiPostIncOp` 62 / 64, `vpiPreIncOp` 63 / 65, `vpiPostDecOp` 64 / 66, `vpiPreDecOp` 65 / 67, `vpiMatchOp` 66 / 80, `vpiCastOp` 67 / 81, `vpiIffOp` 68 / 82, `vpiWildEqOp` 69 / 83, `vpiWildNeqOp` 70 / 84, `vpiStreamLROp` 71 / 68, `vpiStreamRLOp` 72 / 69, `vpiMatchedOp` 73 / 85, `vpiTriggeredOp` 74 / 86, `vpiAssignmentPatternOp` 75 / 87, `vpiMultiAssignmentPatternOp` 76 / 88, `vpiIfOp` 77 / 89, `vpiIfElseOp` 78 / 90, `vpiCompAndOp` 79 / 91, `vpiCompOrOp` 80 / 92, `vpiImpliesOp` 94 / 93, `vpiInsideOp` 95 / 94, `vpiTypeOp` 81 / 95, `vpiAssignmentOp` 82 / 96.
- Other constants (11): `vpiInterfaceTypespec` 906 / 3001, `vpiSoftDisable` 733 / 3006, `vpiUnit` 602 / 799, `vpiOneStepConst` 9 / 10, `vpiUnboundedConst` 10 / 11, `vpiNullConst` 11 / 12, `vpiIsFinal` 670 / 658, `vpiStartLine` 661 / 6, `vpiEndLine` 663 / 3201, `vpiEndColumn` 664 / 3202, `vpiIsModPort` 669 / 3007.
- Names that Annex M defines through another name (3): `vpiVarBit` = `vpiRegBit` 49 / 3101, `vpiLogicVar` = `vpiReg` 48 / 3102, `vpiArrayVar` = `vpiRegArray` 116 / 3103.

**Annex M names not defined (15):** `vpiUnionNet`, `vpiShortRealNet`, `vpiRealNet`, `vpiByteNet`, `vpiShortIntNet`, `vpiIntNet`, `vpiLongIntNet`, `vpiBitNet`, `vpiInterconnectNet`, `vpiInterconnectArray`, `vpiNettypeDecl`, `vpiNetTypedefAlias`, `vpiConcurrentAssertion`, `vpiColumn`, `vpiCoveredMax`. `vpiConcurrentAssertion` is defined only in its older spelling `vpiConcurrentAssertions` (740), and `vpiCoveredMax` as `vpiCoverMax` (766). The chapter 36 report lists them too (BUG-1).

## 7. Annexes F, N, O, P and Q: Not applicable

These annexes hold nothing that a compiler front end can be tested against.

| Annex | Title | Why not applicable | Related coverage |
| --- | --- | --- | --- |
| F | Formal semantics of concurrent assertions | Defines what sequences and properties mean when they are evaluated. HLC builds a model of the source and does not evaluate assertions. | Their syntax: A.2.10 and A.6.10 (section 2), and the chapter 16 report |
| N | Algorithm for probabilistic distribution functions | The C code behind the `$dist_*` functions: run-time results | Calls to `$dist_*`: the chapter 20 report |
| O | Encryption/decryption flow | Informative: how tools exchange protected source | `` `pragma protect ``: the chapter 34 report |
| P | Glossary | Informative: definitions of terms | - |
| Q | Bibliography | Informative: documents cited | - |

## 8. Test results

All tests were run with HLC 1.84 (built Dec 24 2026) on Windows 11 on Dec 26 2026. The stored logs were made on Linux.

| Run | Result |
| --- | --- |
| Golden logs | 6,495 of 6,497 tests run (2 are on the suite's list of tests that are not run). 6,293 logs are identical to the stored log, 199 differ only in Windows spelling (path separators, `.exe`, blank lines) and 3 differ in content. |
| C++ programs | 2,546 programs built and run: 20,274 cases pass, 0 fail, 609 are skipped |
| Syntax trees | 6,458 tests: 6,139 have a tree in their own log, 319 were run once more with `-d ast` |

The 3 logs that differ in content are described in the report "davtests content outside the coverage reports". The table lists the tests whose results this report relies on. Errors counts the `[ERR]` and `[FTL]` messages, Syntax errors the `[SNT]` messages.

| Test | Named for | Exit code | Errors | Syntax errors | C++ cases |
| --- | --- | --- | --- | --- | --- |
| Bind/Bind | `bind` | 0 | 0 | 0 | 27 cases, all pass |
| BuildOVMPkg/BuildOVMPkg | process suspend, resume in the OVM library | 4 | 56 | 0 | 4 cases, all pass |
| CheckerDecl/CheckerDecl | `restrict`, `untyped`; `always` in a checker | 0 | 0 | 0 | 68 cases, all pass |
| CheckerInst/CheckerInst | `accept_on` | 4 | 1 | 0 | no C++ program |
| CompilerDirectiveDefaults/CompilerDirectiveDefaults | the 6 directives of Annex E | 0 | 0 | 0 | 14 cases, all pass |
| Context/Context | production dpi_task_import_property | 0 | 0 | 0 | no C++ program |
| CovergroupDecl/CovergroupDecl | `bins`, `binsof`, `ignore_bins`, `illegal_bins`, `wildcard` | 0 | 0 | 0 | 66 cases, all pass |
| CrossFunc/CrossFunc | production cross_set_expression | 4 | 4 | 0 | no C++ program |
| DefParamFromParam/DefParamFromParam | defparam | 0 | 0 | 0 | 18 cases, all pass |
| DoWhile/DoWhile | `do` | 4 | 5 | 0 | 8 cases pass, 1 skipped |
| ErrorCatalog/chapter-10/10--error_rules | illegal assignment pattern target | 7 | 7 | 1 | 6 cases pass, 6 skipped |
| ErrorCatalog/chapter-15/15--builtin_class_methods | semaphore methods, mailbox try_peek | 0 | 0 | 0 | 9 cases, all pass |
| ErrorCatalog/chapter-19/19--covergroup_methods | `cross` | 0 | 0 | 0 | 11 cases pass, 1 skipped |
| ErrorCatalog/chapter-19/19--error_rules | production set_covergroup_expression | 7 | 5 | 5 | 11 cases pass, 12 skipped |
| ErrorCatalog/chapter-6/6--error_rules | production type_identifier_or_class_type | 7 | 59 | 1 | 40 cases, all pass |
| ErrorCatalog/chapter-9/9.7--process_randstate | process random state methods | 0 | 0 | 0 | 8 cases, all pass |
| EvalFuncCont/EvalFuncCont | `while` | 0 | 0 | 0 | 9 cases, all pass |
| Google/chapter-10/10.6.1--assign-deassign | procedural assign and deassign | 0 | 0 | 0 | 12 cases pass, 1 skipped |
| Google/chapter-12/12.7.5--dowhile | `do` | 4 | 1 | 0 | 8 cases, all pass |
| Google/chapter-15/15.4--mailbox-blocking | mailbox methods | 4 | 4 | 0 | 10 cases, all pass |
| Google/chapter-15/15.4--mailbox-non-blocking | mailbox methods | 4 | 4 | 0 | 10 cases, all pass |
| Google/chapter-16/illegal_sequence_property_local_variable | `accept_on` | 4 | 9 | 0 | 9 cases, all pass |
| Google/chapter-18/18.10--dynamic-constraint-modification_0 | process status, kill in the UVM library | 4 | 122 | 0 | 4 cases, all pass |
| Google/chapter-18/18.12--randomization-of-scope-variables_1 | `std::randomize` | 4 | 122 | 0 | 3 cases, all pass |
| Google/chapter-18/18.12.1--adding-constraints-to-scope-variables_1 | `std::randomize` | 4 | 122 | 0 | 3 cases, all pass |
| Google/chapter-25/25.8--if_param_kinds | defparam | 0 | 0 | 0 | 6 cases, all pass |
| Google/chapter-26/26.7--pkg_std_randomize_call | `std::randomize` | 0 | 0 | 0 | 3 cases, all pass |
| Google/chapter-26/26.7--pkg_std_weak_reference | weak_reference, declared only | 0 | 0 | 0 | 3 cases, all pass |
| Google/chapter-33/file_in_two_libraries | `library` | 4 | 1 | 0 | 1 case, passes |
| Google/chapter-33/illegal_config | `cell`, `config`, `design`, `endconfig`, `instance`, `liblist`, `library`, `use` | 4 | 2 | 0 | 2 cases, all pass |
| Google/chapter-5/keyword_as_identifier | a keyword used as an identifier | 3 | 0 | 1 | 1 case, passes |
| Google/chapter-9/9.7--process_cls_await | process self, await | 0 | 0 | 0 | 26 cases, all pass |
| Google/chapter-9/9.7--process_cls_kill | process status, kill | 4 | 4 | 0 | 4 cases pass, 1 skipped |
| Google/chapter-9/9.7--process_cls_suspend_resume | process status, kill, suspend, resume | 4 | 6 | 0 | 4 cases pass, 1 skipped |
| LibraryIntercon/LibraryIntercon | `config`, `design`, `endconfig`, `liblist`, `library` | 4 | 4 | 0 | 10 cases pass, 6 skipped |
| PackageDpi/PackageDpi | `context` | 0 | 0 | 0 | 21 cases pass, 1 skipped |
| Sequence/sequence10 | `throughout` | 0 | 0 | 0 | 21 cases, all pass |
| Sequence/sequence11 | `within` | 0 | 0 | 0 | 27 cases, all pass |
| Sequence/sequence7 | `intersect` | 0 | 0 | 0 | 17 cases, all pass |
| Sequence/sequence9 | `first_match` | 0 | 0 | 0 | 19 cases, all pass |
| SizeQueries/SizeQueries | `shortint` | 0 | 0 | 0 | 30 cases, all pass |
| Sky130Udp/udp_dff_p/sky130_fd_sc_hd__udp_dff_p | production edge_symbol | 0 | 0 | 0 | no C++ program |
| SpecifyBlock/SpecifyBlock | `noshowcancelled`, `pulsestyle_ondetect`, `pulsestyle_onevent`, `showcancelled` | 4 | 79 | 0 | 26 cases, all pass |
| TaskProto/TaskProto | production dpi_task_proto | 0 | 0 | 0 | no C++ program |
| TestMacros/TestMacros | production module_path_mintypmax_expression; directives of Annex E | 7 | 3 | 2 | 4 cases, all pass |
| Udp/Udp | production udp_initial_statement; production init_val | 0 | 0 | 0 | no C++ program |
| UnitLibrary/UnitLibrary | production include_statement; `cell`, `config`, `design`, `endconfig`, `include`, `instance`, `liblist`, `library`, `use` | 4 | 5 | 0 | no C++ program |
| Verilator/t_dpi_2exp_bad | production c_identifier | 4 | 1 | 0 | no C++ program |
| Verilator/t_inside | `do` | 0 | 0 | 0 | no C++ program |
| Verilator/t_pp_pragmas | directives of Annex E | 4 | 3 | 0 | no C++ program |
| VpiWalks/VpiWalksScr1 | `vpi_free_object()` | 4 | 5 | 0 | 3 cases, all pass |
| VpiWalks/VpiWalksUVM | `vpi_free_object()` | 4 | 2350 | 0 | 3 cases, all pass |
| Yosys/sva/sva_range.sv | `until` | 0 | 0 | 0 | no C++ program |
| YosysTestSuite/sva/sva_range | `until` | 0 | 0 | 0 | no C++ program |
| YosysTests/verific/verific | `until_with` | 4 | 77 | 0 | no C++ program |
| black-parrot/bp_top/syn/BlackParrot | production finish_number | 4 | 99 | 0 | no C++ program |

## 9. Changes since the report of Dec 19 2026

The report of Dec 19 used HLC 1.84 built Dec 11 2026 and the suite at commit bd6dd7023. It ran 37 golden-log tests; this one ran all tests.

| Annex | Dec 19 | Now | Why |
| --- | --- | --- | --- |
| A | 67 of 72 subclauses | 720 of 749 productions; 61 of 72 subclauses complete | The old report counted the chapter tests of the clauses behind each subclause. This one measures every production, so one missing production makes a subclause partly covered. The 5 subclauses that had no chapter test, A.4.1.3 and A.7.1 to A.7.4, have some now. |
| B | 234 of 248 | 239 of 248 | Chapter tests now use `eventually`, `large`, `nexttime`, `s_nexttime`, `weak` |
| C | 3 of 12 | 4 of 12 | Two new C++ programs call `vpi_free_object()` |
| G | 21 of 26 | 22 of 26 | Correction: the old report missed that 9.7--process_cls_kill calls `status`, written without parentheses |
| K | 448 of 449 constants | 457 of 458 names | Names defined through other names, functions and structures are now compared too |
| M | 323 of 392 constants | 327 of 399 names | `vpiDefaultDisableIff` now has the annex value 710. Correction: `vpiStartLine` is defined, but as `vpiLineNo` (6 instead of 661), so it now counts as another value. The names defined through other names are new; three of them have another value. |
| D, E, F, H, I, J, L, N, O, P, Q | D 0 of 20; E 6 of 6; H and J Not covered; I and L Not provided; F, N, O, P and Q Not applicable | D 0 of 20; E 6 of 6; H and J Not covered; I and L Not provided; F, N, O, P and Q Not applicable | No change |

## 10. What is not checked, and open items

**What this report does not check**

- Covered means that HLC processes the item without an error about it. Whether HLC builds the right model is judged in the chapter reports, for the chapter tests only.
- A production counts as used when one test uses it once. Combinations of productions are not measured.
- For Annexes K and M the names, values, prototypes and structure members were compared as text; no C program was compiled against the headers.
- The missing items were not turned into tests. Where the text gives an HLC result for one, it comes from a repro of a chapter report, which was run again with this HLC build, or, for two arguments of `$setuphold`, from repro r03 of this report.
- All runs are on Windows 11. The stored logs come from Linux, and all but 3 of them have the same content.

**Open items.** Each missing item is a candidate for a new test; none was written for this report.

| Annex | Missing | Candidate test |
| --- | --- | --- |
| A | Method, class and constraint specifiers, block event expressions, two PATHPULSE$ limits, edge descriptors that start with x or z | The repros of the chapter 8, 18, 19, 30 and 31 reports, turned into tests once HLC accepts the syntax |
| A | Productions that HLC accepts with model errors: transition repetition, `matches` in a cross bin, the edge-control specifier, concatenations in a module path condition, the timecheck condition of `$setuphold` | The repros of the chapter 19, 30 and 31 reports with C++ checks of the model; skipped until the bugs are fixed |
| A | Productions that HLC accepts: a PATHPULSE$ limit in parentheses, the timestamp condition and the delayed signals of `$setuphold`, the sixth argument of `$timeskew`, a scalar constant in a timing check condition, a conditional module path expression | Tests for 30.7.1, 31.3.3, 31.4.2, 31.7 and 30.4.4.1 with C++ checks of the arguments |
| A | An assignment pattern as an assignment target, a let in a constant expression, triple-quoted strings | Tests for 10.9, 11.12 and 5.9 |
| A | An escaped identifier that ends with a tab or a newline; HLC rejects both | A test for 5.6.1 with both endings, skipped until HLC accepts them |
| A | The 9 productions that only golden-log tests use | C++ programs for the tests named in section 2 |
| B | `implies`, `s_until`, `s_until_with`, `reject_on`, `sync_accept_on`, `sync_reject_on` | Extend property_operators (chapter 16) with these operators in legal properties |
| B | `ifnone`, `wait_order`, `incdir` | Tests for 30.4.4.4, 15.5.4 and 33.3.1 (a library map file with `-incdir`) |
| B | `include`, `until`, `until_with` | C++ programs that check the model; no C++ program uses these keywords today |
| C | C.2.2 `$sampled` with a clocking event, C.2.3 `ended`, C.2.6 linked lists, C.2.8 operator overloading | A test per construct that records what HLC does with it. The standard removed them, so this documents HLC's behavior, not a requirement. |
| C | C.2.1, C.2.5, C.3 and C.4.3: C interfaces | Not testable from SystemVerilog source; needs C or C++ code against the installed headers |
| D | all 20 optional system tasks | A test that records whether HLC accepts each task. The annex is optional, so a rejection is not a defect. |
| G | weak_reference new, get, clear, get_id | Extend 26.7--pkg_std_weak_reference to call the methods |
| G | process status, kill, suspend and resume in a chapter test that loads the std package | Run 9.7--process_cls_kill and 9.7--process_cls_suspend_resume without `-nobuiltin`. The chapter 9 report did this in its repros r07 and r08, and HLC gave no message. |
| H, J | DPI C layer, `-sv_lib`, `-sv_liblist`, `-sv_root`, bootstrap file | For the HLC owners: whether HLC should accept these options |
| I, L | `svdpi.h`, `vpi_compatibility.h` | For the HLC owners: whether HLC should install these headers |
| K, M | `vpiVariables`, `t_vpi_value`, and the 72 Annex M names with another value or not defined | For the HLC owners: whether the differences are intended. A C++ test could then check the installed values against the annex. |
