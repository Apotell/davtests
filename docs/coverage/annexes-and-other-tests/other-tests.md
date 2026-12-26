# davtests content outside the coverage reports

**Verdict.** 4,859 of the 6,497 davtests tests are in no chapter report. 3,641 of them come from the test suites of other projects, and 932 were written for HLC. With HLC 1.84 built Dec 24 2026, 4,854 of the 4,857 tests that run on Windows give their stored log. The other three: two Verilator tests end HLC with a stack overflow, which their stored Linux logs do not show, and one test prints another syntax tree. No case of the 908 C++ programs fails. Their skipped cases hold 180 known gaps, and 58 of these are in no chapter report. Six kinds of errors that HLC reports on suite tests are wrong, because the code is legal; the chapter reports have only a part of one of them (section 2). Separately, 97 of the 1,638 chapter programs are described in no chapter report; 63 of them test clause 28.

## Scope and method

This report covers the tests, support files and source files of davtests that the reports of chapters 5 to 40 do not cover, and says what each group is for. No test was written or changed for it.

| Item | Value |
|---|---|
| Product under test | HLC 1.84, built Dec 24 2026, on Windows 11 |
| Test suite | davtests at commit 1d60d34fe (Dec 24 2026) |
| Tests counted | 6,497: every command file (`.hlc`). 6,495 have a stored log. The other two, SimpleParserTest/SimpleParserTestCache and wav-lpddr-hw/verif/run/Lpddr, are never run. |
| Runs | Dec 26 2026: 6,495 golden-log tests and all 2,546 C++ programs |
| Chapter tests | 1,638: the tests under hlc/Google/chapter-N that have a C++ program, as in the chapter reports. One test in these folders, 24.7--program_exit_outside_program, has none and is counted in this report. |
| Tests in this report | 4,859: all other tests |

**Two kinds of test**

- A golden-log test is a command file with a stored log. HLC runs on the sources, and the new log is compared with the stored one. It shows that HLC behaves as before, not that the behavior is right.
- A C++ program (`test_*.cpp`) sits beside a command file and checks the messages and the model HLC gives. Its test cases pass, fail or are skipped.

**Method**

- The logs are compared as text, after davtests' own scripts/log_compare.py has removed the order of messages and the run times. The stored logs were made on Linux.
- "Same log" means identical text. "Same except Windows spelling" means the text differs only by backslashes in paths, `.exe` in program names, or empty lines in captured console output. A test "gives its stored log" when either is true.
- The logs end with a coverage section that a Python module of the Linux build writes. The Windows release has no such module, so this section is left out.
- The purpose of each of the 932 tests written for HLC was read from its source, command file and log. The areas they are grouped in are an interpretation. The purposes of the suites come from their own files and folder names.
- For the skipped cases, the skips were switched off in a copy of the C++ programs, by davtests' scripts/unskip.py and for 13 cases by hand, and the copy was built and run.
- The list of all 4,859 tests with one line on each, tests-outside-reports.csv, comes with the data of this report.

## 1. Summary: what the chapter reports leave out

| Group | Tests | With a C++ program | Give their stored log | Different log | Not run | What it is for |
|---|---|---|---|---|---|---|
| Suites of other projects (section 2) | 3,641 | 177 | 3,639 | 2 | 0 | Test suites, cell libraries and designs of other open-source projects: broad SystemVerilog and Verilog code |
| Tests written for HLC (section 3) | 932 | 543 | 929 | 1 | 2 | One feature, message or option each, and complete designs |
| Google/generic (section 4) | 259 | 171 | 259 | 0 | 0 | Short snippets of basic constructs, most without the declarations around them |
| Google/generated (section 4) | 14 | 14 | 14 | 0 | 0 | The assignment operators (11.4.1), and one file that holds only a comment |
| Google/testbenches (section 4) | 11 | 2 | 11 | 0 | 0 | UVM testbenches with agents, drivers, monitors, scoreboards and sequences |
| Google/sanity (section 4) | 1 | 0 | 1 | 0 | 0 | Shows that HLC reports a deliberate syntax error |
| Chapter test without a C++ program (section 4) | 1 | 0 | 1 | 0 | 0 | 24.7--program_exit_outside_program: calls `$exit` outside a program block |
| Total | 4,859 | 907 | 4,854 | 3 | 2 | Everything outside the chapter reports |

One more C++ program, hlc/CmdArgs/test_CmdArgs.cpp, belongs to no single command file: its 30 cases run HLC with wrong command-line arguments and check the messages.

## 2. Suites of other projects

These 3,641 tests keep a check on real code that nobody wrote with HLC in mind. Most have only a stored log; 177 have a C++ program.

| Suite | Tests | With a C++ program | Cases passed | Cases skipped | Tests with an error message | What it is for |
|---|---|---|---|---|---|---|
| Verilator | 837 | 12 | 61 | 0 | 207 | Tests of the Verilator simulator: wide language coverage, including code it must reject (names that contain _bad) |
| Icarus | 697 | 45 | 78 | 4 | 49 | Tests of the Icarus Verilog simulator: its main collection, tests with user-defined system tasks (vpi) and contributed tests |
| YosysTests | 668 | 17 | 125 | 1 | 154 | The separate test collection of the Yosys synthesis tool: regressions, architectures, back ends and front ends |
| UtdSV | 300 | 1 | 5 | 0 | 177 | Verilog files of the utd-SystemVerilog parser project, most of them modules of a processor compiled one by one |
| YosysTestSuite | 281 | 26 | 110 | 5 | 58 | The tests in the Yosys source tree, one test per source file, all with the same options |
| Yosys | 253 | 37 | 134 | 7 | 37 | A smaller set of the same Yosys tests: 231 of its 253 tests have the same source as a YosysTestSuite test |
| XilinxUnisimLibrary | 250 | 0 | 0 | 0 | 57 | Models of the cells of Xilinx FPGAs, one test per cell |
| Sky130Cell | 186 | 1 | 7 | 0 | 122 | Models of the standard cells of the SkyWater 130 nm chip process, one test per cell |
| Zachjs | 122 | 34 | 108 | 3 | 14 | Tests of sv2v, a converter from SystemVerilog to Verilog |
| Sky130Udp | 23 | 0 | 0 | 0 | 2 | The user-defined primitives of the SkyWater 130 nm process |
| YosysOldTests | 10 | 1 | 3 | 0 | 0 | Larger designs used as tests for Yosys, such as an AES core and openMSP430 |
| YosysBigSim | 8 | 3 | 11 | 0 | 0 | Larger designs Yosys simulates after synthesis, such as an ARM and an MSP430 processor |
| black-parrot-2024 | 6 | 0 | 0 | 0 | 6 | The BlackParrot 64-bit RISC-V multicore processor, version of 2024, in six configurations |
| All suites | 3,641 | 177 | 642 | 20 | 883 | 3,639 of the 3,641 tests give their stored log |

**Folders of the larger suites.** The number after each folder is its count of tests.

| Suite | Folders |
|---|---|
| Icarus | ivltests 663, vpi 27, contrib 7 |
| YosysTests | regression 168, misc 137, simple 114, backends 77, frontends 72, architecture 47, yosys 30, equiv 20, bigsim 2, verific 1 |
| YosysTestSuite | asicworld 80, simple 61, arch 22, hana 21, opt 14, errors 13, various 12, sva 11, memories 9, sat 9, svinterfaces 8, lut 6, svtypes 6, techmap 6, liberty 1, proc 1, rpc 1 |
| Yosys | asicworld 80, simple 62, hana 21, opt 14, errors 13, various 12, sva 11, memories 9, sat 9, svinterfaces 8, lut 6, techmap 6, liberty 1, proc 1 |
| Zachjs | basic 54, relong 54, lex 10, lib 2, resolve 2 |
| Sky130Cell | cells 163, models 23 |

### What HLC reports on these suites

A test with an error still passes when the stored log holds the same error. The errors are therefore known, and most have a cause in the source. The table names the most frequent kind of error of each suite. The message is one example of that kind; the count holds for the kind, so all tests with a syntax error count together, whatever its text.

| Suite | Tests with an error | Most frequent kind of error, one message | Tests with this kind of error | Cause |
|---|---|---|---|---|
| Verilator | 207 | `Syntax error: missing 'ref' at 'ref'` | 70 | HLC reads a `.v` file as Verilog. 28 of the 70 tests use SystemVerilog keywords, such as `final`, in a `.v` file; with the option -sverilog they get no syntax error. 13 more have _bad in the name, for code Verilator must reject. The other 29 hold text made for Verilator's own test scripts, such as lines with an error directive, C++ code or undefined macros, or forms the standard does not allow; three of them, t_hierarchy_identifier, t_preproc_kwd and t_preproc_def09, also show an error of HLC on legal code (see the next table). |
| Icarus | 49 | `System task or function "$test" is not defined.` | 22 | All 22 are in the vpi folder: the C code that defines the system tasks is not part of the run. |
| YosysTests | 154 | `"top" is defined more than once` | 60 | The source files of one test define the same module more than once. |
| UtdSV | 177 | `Type "sink" is not defined.` | 171 | Each file is compiled alone, without the modules it instantiates. |
| YosysTestSuite | 58 | `Syntax error: missing ';' at 'x'` | 36 | Forms that only Yosys accepts, such as `module top(...);`, module names that start with $, a comma at the end of a port list or ~& between two operands; four testbenches with the undefined macro outfile; and files with deliberate syntax errors. |
| Yosys | 37 | `Syntax error: missing ';' at 'x'` | 8 | Files with deliberate syntax errors (folder errors). |
| XilinxUnisimLibrary | 57 | `Type "SIP_FE" is not defined.` | 57 | In 47 of the tests the cell uses an internal module of the vendor that the library folder does not hold. In the other 10, such as MMCME2_BASE, it uses another cell of the library, which the test does not compile. |
| Sky130Cell | 122 | `Invalid connection to a primitive terminal: "X".` | 118 | The file sets `default_nettype none` and connects an output declared without a net type to a gate. In a small repro, the same module without the directive gets no message. |
| Zachjs | 14 | `Syntax error: mismatched input '$' expecting <EOF>` | 11 | The tests by folder: lex (macros and lexer) 5, basic 3, resolve 2, lib 1. The 5 tests of folder lex hold legal code that HLC rejects (see the next table); macro_sv has a second error, about mixed quotes. Of the others, two use a macro that the file does not define, three mix plain quotes with the special macro quotes of 22.5.1 in a way the standard reads differently, and one declares ports in a module without a port list. |
| Sky130Udp | 2 | `Invalid ports or declarations in primitive "sky130_fd_sc_hd__udp_mux_4to2".` | 2 | The primitive lists its output last; the standard wants the output first (29.3.1). |
| YosysOldTests | 0 | none | 0 | No test of this suite gets an error. |
| YosysBigSim | 0 | none | 0 | No test of this suite gets an error. |
| black-parrot-2024 | 6 | `Port "oclk_i" is connected by name but nothing of that name is declared before the instance` | 6 | HLC is wrong: the module declares these ports (see the next table). The other errors are 5 modules that exist in the folder but are not in the file list, such as `bsg_clkgate_optional`, and 2 module names that the sources misspell, `bsg_lru_psuedo_tree_encode` and `bsg_array_cocentrate_static`. |

Of the 152 Verilator tests with _bad in the name, 55 get an error from HLC. Whether the other 97 break a rule of the standard was not checked.

**Errors on legal code.** Six kinds of errors turned out to be wrong. The chapter reports have only a part of the last one. Each was shown again with a small file that also holds a control case HLC handles well (r04 to r09 in the data of this report).

| Clause | What HLC does | What the standard says | Message | Tests |
|---|---|---|---|---|
| 23.3.2.3, 23.3.2.4 | Rejects a port connection without a signal name, such as `.clk` or `.*`, when it comes from a macro that is defined above the declaration of the signal: above the module, or in the module before the declaration. A macro defined after the declaration is accepted. HLC looks for the signal above the macro text, not above the place where the macro is used (interpretation). The chapter 22 report has the wrong positions (BUG-4), but not this error. | The port connects to the signal of the same name in the module that holds the instance. | `[ERR:CP3202] Port "iclk_i" is connected by name but nothing of that name is declared before the instance` | All 6 black-parrot-2024 tests and the 3 black-parrot tests, 84 messages each |
| 5.6.1 | Rejects an escaped identifier, such as `\abc`, that ends with a newline or a tab. One that ends with a space is accepted. | Escaped identifiers "end with white space", which includes tabs and newlines (5.3). | `[SNT:PA1510] Syntax error: mismatched input`, at the backslash | Verilator/t_hierarchy_identifier |
| 22.5.1 | Rejects a macro use with a newline between the macro name and the left parenthesis of its arguments. A space or a tab is accepted. | "White space shall be allowed between the text macro name and the left parenthesis in the macro usage." | `[ERR:PP1251] Macro "FOO" has arguments and must be used with parentheses` | Zachjs/lex/macro_whitespace_sv and Zachjs/lex/macro_whitespace_v |
| 22.5.1 | Replaces a macro argument also inside the name of a system task: with the argument `display` in the macro text `$display(display);` and the actual argument "a", it reads `$"a"("a");` (interpretation). | A name after $ is the name of a system task or function (5.6.3), so the word is not an argument there. | `[SNT:PA1510] Syntax error: no viable alternative at input '$"display"'` | Zachjs/lex/macro_sv, Zachjs/lex/macro_iv_sv and Zachjs/lex/macro_iv_v |
| 22.5.1 | Loses the default of a macro argument that is empty, such as `b=`, or a pair of parentheses, `b=()`, unless it is the first argument. A use without this argument is then an error. | The default text may be "explicitly specified to be empty by adding an = token after the formal argument name". | `[ERR:PP1253] Missing argument "4 (WITH_C_)" in the use of macro "DV_CHECK_FATAL"` | IbexGoogle, 20 messages, and Verilator/t_preproc_def09 |
| 22.14 | Still reserves most of the newer keywords in a block of an older version. Under "1364-1995" these are 20 of the 21 keywords that came with 1364-2001; under each of the three 1364 versions, 85 of the 97 that came with 1800-2005; under "1800-2005", all 23 that came with 1800-2009. A few words, such as `logic` and `bit`, do become free, but only when no later `begin_keywords` of the same file names a newer version. The chapter 22 report has the other side of this for one word: `interface` still works as a keyword under "1364-2005" (BUG-11). | "only the identifiers listed as reserved keywords in the specified version are considered to be reserved words" | `[SNT:PA1511] "bit" is a reserved keyword and cannot be used as a name` | Verilator/t_preproc_kwd, in the blocks of 1364-1995, 1364-2001, 1364-2005 and 1800-2005 |

**White space.** HLC accepts a form feed nowhere, although the standard counts it as white space (5.3). No source file of the suites holds one, so no test shows it (r10 in the data of this report). The chapter 5 report lists it as not tested.

**Verilator tests that need -sverilog.** These 28 tests get no syntax error when the option is added to their command files: t_assert_cover, t_bind2, t_dpi_context, t_dpi_imp_gen, t_dpi_openfirst, t_dpi_vams, t_embed1_child, t_enum_large_methods, t_final, t_flag_parameter, t_for_comma_bad, t_func_named, t_math_pow, t_math_svl, t_runflag_seed, t_stream3, t_string, t_string_type_methods, t_struct_param, t_sv_cpu, t_sys_file_basic, t_sys_fread, t_var_ref_bad2, t_var_ref_bad3, t_var_tieout, t_vpi_memory, t_vpi_unimpl, t_vpi_var.

## 3. Tests written for HLC

Of the 932 tests, 526 check a language feature, 253 deal with illegal code or an error message, 79 with an option of HLC or a file problem, and 74 compile a complete design. 543 have a C++ program, with 5,368 cases passed and 186 skipped. The table lists the tests by area and by family. The 72 whole designs and testbenches of its last row have a table of their own below.

| Area or family | Tests | With a C++ program | Cases passed | Cases skipped | Kinds | Three examples |
|---|---|---|---|---|---|---|
| Parameters | 93 | 62 | 763 | 10 | feature 70, error 16, option 6, design 1 | LoopParam: two module parameters defined in terms of each other, which is illegal; HLC reports no error; PackageTypeParam: type parameter defaulting to a package-scoped struct typedef, used for module ports; ParamScope: same-named parameters in nested modules resolving to the right scope in overrides |
| Expressions, operators, constants and selects | 92 | 37 | 312 | 8 | feature 67, error 23, option 2 | ConstCapital: based literals with uppercase base letters such as 32'H and 32'Sd in parameters and comparisons; BitSelectPartSelectInFunction: bit-select and part-select of a function-local two-dimensional packed array; StreamingOp: streaming concatenations with left and right shift, with and without slice size, on undeclared names |
| Tasks, functions and system calls | 81 | 48 | 347 | 7 | feature 65, error 16 | FuncArgsByName: function calls with named, positional and reordered named arguments, with the discarded return value reported; DpiChandle: DPI-C import of functions returning and taking a chandle; BuiltinSystemTF: calls to a long list of built-in system tasks and functions with no arguments |
| Types, structures, enums, nets and arrays | 77 | 39 | 338 | 10 | feature 57, error 19, option 1 | EnumConst: enum with explicit packed base type and constants defined by concatenations; StructStructHierPath: nested packed struct member path in a port typed from an unimported package typedef; undefined type reported; TypedefUnpacked: typedef of an unpacked array of packed structs used through a package scope |
| Hierarchy, instances, binding and ports | 66 | 42 | 387 | 10 | feature 44, error 19, option 2, design 1 | BlackboxMissingDef: instance of an undefined module with parameter overrides, reported as undefined type; HighConnPart: positional and named port connections using part-selects and nets under default_nettype none; MultiPort: input port of unpacked struct type imported from a package; invalid net data type must be reported |
| Generate blocks | 56 | 36 | 248 | 21 | feature 38, error 18 | GenScopeFunc: function declared in a generate block and called through the block name from a continuous assignment; DoubleLoop: nested loop generate constructs with and without begin-end wrappers and block names; GenerateModule: nested generate for and if blocks with module instances; undefined module types reported |
| Packages, imports and compilation units | 45 | 38 | 404 | 10 | feature 28, error 15, option 2 | PackageOrder: chain of packages importing each other in dependency order, compiled as one file unit; CrossFileDefinitionsNoFileUnit: UDP, module, interface and program definitions used from a later file in one compilation unit; PkgImportPkg: package importing a package and module header import; undeclared port type reported |
| Procedural code and control flow | 38 | 23 | 184 | 8 | feature 24, error 11, option 2, design 1 | ForeachForeach: nested foreach loops over associative arrays indexed by a class type, the inner using the outer iterator; CaseFullElab: case statements with default branch in a clocked always block of a state machine; ProcForLoop: for loops with local int variables and assignment or increment steps; HLC only warns about the call of an undeclared function |
| Preprocessor and compiler directives | 35 | 28 | 461 | 12 | error 17, feature 12, option 6 | 1364_2005: verilog-2005 keyword set via begin_keywords lets bit be a plain reg identifier; PreProcMacro: macro whose arguments name directives and default values; undefined macro arguments reported; PreprocLine: the line directive with macro arguments and an include of a missing file reported |
| Classes, constraints, randomization and coverage | 34 | 6 | 120 | 2 | error 18, feature 16 | ClassMini: virtual class with pure virtual task extended by a concrete class, used from a module; CovergroupDecl: covergroups in modules with coverpoint bins, wildcard and illegal bins, crosses, binsof and options; ClassMemberFunc: out-of-block method using a typedef of a class specialization with too many parameter overrides |
| Assertions, sequences, checkers and clocking | 33 | 10 | 222 | 1 | feature 22, error 10, design 1 | CheckerDecl: checker declarations with typed and untyped formals, data declarations, assertion items, functions and procedures; ClockingDrive: clocking drives with nonblocking assignment, cycle delays and intra-assignment cycle delays; ExpectStmt: expect statement with a clocked sequence of two signals separated by a cycle delay |
| Command line, files and libraries | 31 | 20 | 153 | 6 | option 22, error 9 | DashYTest: library directory option resolving an undefined module AND from a library file, with synthesis option; ParamFileNoTop: parameter override option with a -top name that does not exist in the design; FileListWithCompressed: gzip-compressed source file named on the command line next to a plain source file |
| Interfaces and modports | 29 | 24 | 242 | 3 | feature 16, error 9, design 4 | InterfacePortRules: illegal interface, modport, port and interconnect connections, each reported at the offending construct; InterfaceIdentifiers: interface identifiers in ANSI and non-ANSI ports, modports, arrays, virtual interfaces and extern subroutines; ModportIODecl: modports with expression ports, clocking blocks, ref items, access limits to unlisted objects and specify path sources |
| Gates, UDPs and specify blocks | 6 | 4 | 62 | 1 | feature 5, error 1 | Gates: survey of gate primitives including arrays of gate instances, tristate and switch primitives; SpecifyBlock: specify block with specparams, path delays of all value counts, pulsestyle, showcancelled and timing checks; Udp: user-defined primitives: combinational, level-sensitive, edge-sensitive, with initial value and attributes |
| Family NetsAndVariables: net or variable kind of every declaration and port, and default_nettype | 53 | 53 | 298 | 8 | feature 35, error 18 | Implicit: explicit wire and logic next to implicit nets created by continuous assign targets; MissingArgument: default_nettype directive without an argument must be rejected; Program: program with ports, a net, a variable, continuous assign and initial block |
| Family CmdArgs: wrong or missing command-line arguments and files | 36 | 4 | 4 | 0 | option 36 | CacheNotCreatable: cache option naming a path below a regular file, reported as cache directory that cannot be created; DashFMissing: command file option naming a file that does not exist, reported as a fatal error; TimescaleEmpty: timescale option with an empty value, reported as requiring a value |
| Family ErrorCatalog: one file of illegal code per chapter of the standard (3 to 35), and built-in methods | 31 | 31 | 232 | 57 | error 26, feature 5 | 13--error_rules: illegal task and function uses from Clause 13: output arguments, constant function, omitted arguments, discarded return; 29--error_rules: illegal UDP declarations: output not first, initial assigning an input, two edges in one table row; 5--error_rules: untyped assignment pattern without context, flattened struct literal, and recursive method call without parentheses |
| Family Sequence: operators of sequence expressions | 24 | 24 | 498 | 10 | feature 22, error 2 | sequence11: sequence using the within operator between a delayed sequence and a cycle delay; sequence17: non-consecutive repetition a[=2] in a sequence; sequence22: sequence whose formal arguments have the direction input without local, which is a syntax error; named actual arguments |
| Complete designs and verification libraries | 72 | 14 | 93 | 2 | design 66, error 6 | See the next table |

### Complete designs and verification libraries

72 tests compile whole designs and testbenches, and 54 of them get error messages. The column Errors counts the error and syntax error messages. Each test counts once in this list, under the source of most of its messages:

- In 21 tests from the files of a verification library: UVM, OVM or VMM (section 9 for UVM).
- In 15 tests from names, modules, macros or include files that are not part of the run.
- In 7 tests from HLC's check of the model it builds, with messages such as `Design model reference ... is not bound`: AVLMM, cv32a6_imac_sv32, cv64a6_imafdc_sv39, cv64a6_imafdc_sv39_hpdcache, cv64a6_imafdch_sv39, VpiWalksScr1, Xgate. The four cva6 tests among them also miss 5 modules.
- In the 3 tests of black-parrot from the wrong error on ports in macros (section 2).
- In 8 tests from other rules, such as a module that is defined more than once: AxiInterconnect, Earlgrey_Verilator_01_05_21, Earlgrey_Verilator_0_1, NyuziProcessor, SimpleParserTest, YosysCam, YosysIce40, YosysSmall.

Earlgrey_nexysvideo gets only fatal messages: HLC says that 394 source files do not exist, although they are in tests/Earlgrey_nexysvideo. They lie outside the folders that the command file names with -wd, so HLC compiles none of them. With the parent folder added as a -wd folder, HLC finds such files.

| Test | What it is | Errors | Stored log |
|---|---|---|---|
| AmiqEth | UVM, OVM and UVM-connect packages with Ethernet verification environment, many include directories and defines | 186 | same except Windows spelling |
| AmiqSimpleTestSuite | SVAUnit test suite with UVM, APB interface and DPI imports compiled as one large file set | 165 | same except Windows spelling |
| ApbSlave | APB slave design and SVUnit testbench using wildcard port connection and case state machine | 0 | same except Windows spelling |
| ariane/Ariane | Ariane RISC-V core built from a file list, with vendor IP modules missing | 3 | same log |
| ArianeElab | Trimmed Ariane RISC-V core with packages, packed structs and generate-selected FPU instance hierarchy | 18 | same log |
| ArianeElab2 | Trimmed Ariane core extended with a generate-for FPU format slice block and undefined references | 17 | same log |
| AVLMM | Avalon memory-mapped testbench with undefined interconnect type and packages, using file-unit compilation | 111 | same log |
| AxiInterconnect | AXI interconnect wrapper with a library search directory, reporting system tasks outside procedural blocks | 12 | same log |
| AzadiRTL | Azadi RTL design compiled from a file list, with undefined cells and multi-process assignment errors | 13 | same log |
| black-parrot/bp_top/syn/BlackParrot | BlackParrot multicore built from a file list, with library modules missing | 99 | same log |
| black-parrot/bp_top/syn/BlackUcode | BlackParrot microcode configuration built from a file list, with library modules missing | 99 | same log |
| black-parrot/bp_top/syn/BlackUnicore | BlackParrot unicore configuration built from a file list, with library modules missing | 99 | same log |
| BlackBePipeInt | BlackParrot back-end pipeline integer unit as one very large source file | 0 | same log |
| BlackParrotConf | BlackParrot configuration package with many enums and structs, with undefined types | 40 | same log |
| BlackParrotParam | BlackParrot parameters package and module using undeclared signals | 3 | same log |
| BuildOVMPkg | Build of the OVM 2.1.2 class library package with include directories | 56 | same except Windows spelling |
| BuildUVMPkg | Build of the UVM 1800.2-2017 class library package without the read cache | 127 | same except Windows spelling |
| Compl1001 | Single module of several hundred reg declarations and expressions with odd ranges | 0 | same log |
| CoresSweRV | SweRV RISC-V core testbench compiled with include paths, defines, a file list and a named top module | 0 | same log |
| CoresSweRVMP | SweRV RISC-V core testbench compiled with include paths, defines, file list, top module and multi-processing option | 0 | same log |
| cva6/cv32a6_imac_sv32 | CVA6 32-bit core configuration built from a file list that misses 5 modules, 3 of them cache SRAMs | 40 | same log |
| cva6/cv64a6_imafdc_sv39 | CVA6 64-bit imafdc core configuration built from a file list that misses 5 modules, 3 of them cache SRAMs | 40 | same log |
| cva6/cv64a6_imafdc_sv39_hpdcache | CVA6 64-bit core with HPDcache built from a file list that misses 5 modules, 3 of them cache SRAMs | 40 | same log |
| cva6/cv64a6_imafdch_sv39 | CVA6 64-bit core with hypervisor extension built from a file list that misses 5 modules, 3 of them cache SRAMs | 40 | same log |
| Driver | UVM driver class, SVUnit packages and testbench compiled together with VCS-style options | 135 | same except Windows spelling |
| Earlgrey_0_1 | Earlgrey top-level design compiled from a file list with define and parse option | 4 | same log |
| Earlgrey_nexysvideo | Earlgrey FPGA design; the command names the sources outside its working folder, so HLC compiles none of them | 0 (400 fatal) | same except Windows spelling |
| Earlgrey_Verilator_01_05_21 | Earlgrey Verilator top design compiled from a file list with explicit top and low-memory option | 12 | same log |
| Earlgrey_Verilator_0_1 | Earlgrey Verilator top design compiled from a file list with parse option | 9 | same log |
| Ibex | Ibex RISC-V core with UVM library, include directories, defines and file list; call-without-parentheses errors reported | 147 | same except Windows spelling |
| IbexGoogle | Ibex testbench with UVM, vendor-style options and file list; include macro definition syntax errors reported | 175 | same except Windows spelling |
| IncompTitan | Large OpenTitan-style design of 154 files with packages, include directories and undefined package types | 237 | same log |
| MiniAmiq | Compilation of UVM 1.2 and SVAUnit packages with DPI imports in an interface and many include directories | 155 | same except Windows spelling |
| Monitor | UVM monitor class with virtual interface and clocking block compiled with UVM, SVUnit and SVAUnit libraries | 160 | same except Windows spelling |
| NyuziProcessor | Nyuzi processor testbench with interface arrays and library directories; duplicate package and interface definitions reported | 174 | same log |
| oh/BasicOh | Open Hardware async FIFO with a command file and library extension; library cells missing | 65 | same log |
| OneAnd | AND gate module with testbench using $monitor and immediate assertions, compiled with -sv options | 0 | same log |
| OneFF | D flip-flop with asynchronous reset and a testbench with immediate assertions | 0 | same log |
| Opentitan/Earlgrey | OpenTitan Earlgrey top level design with many include directories and synthesis define; undefined library cell types reported | 8 | same log |
| Opentitan | OpenTitan design and UVM testbench files compiled together; calls without parentheses reported | 120 | same except Windows spelling |
| OVMSwitch | OVM 2.1.2 testbench for a switch design, with interface and class library; calls without parentheses reported | 44 | same except Windows spelling |
| rggen/Rggen | Register-block generator RTL with packages and interfaces, using a define and a top-module option | 0 | same log |
| RiscV | Verilog RISC-V core and testbench with many command-line options; undefined VCS system tasks reported | 5 | same log |
| Rp32/rp32 | RISC-V SoC and core design with packages; undefined vendor memory modules reported | 15 | same log |
| Rsd | Out-of-order processor design with many files, defines and top-module option; unresolved package items reported | 13 | same log |
| Scoreboard | UVM scoreboard class with SVUnit test bench, including UVM and SVUnit packages | 142 | same except Windows spelling |
| Scr1 | SCR1 RISC-V core design with include directory option | 0 | same log |
| Scr1SvTests | SCR1 core with AXI testbench selected by a top-module option | 0 | same log |
| SeqDriver | UVM sequence item and driver testbench with clocking block interface; call syntax errors reported | 135 | same except Windows spelling |
| SimpleClass1 | UVM-style classes and packages declared twice, used before declaration, with undefined names; duplicate definition errors | 158 | same except Windows spelling |
| SimpleOVM | OVM library compiled as a package with -fileunit; calls without required parentheses reported | 56 | same except Windows spelling |
| SimpleParserTest | Set of classic Verilog designs (arbiter, FIFO, UART, encoder) with duplicate modules and undeclared ports | 47 | same log |
| SimpleUVM | Small UVM testbench with a design and a bound interface, using the UVM library | 123 | same except Windows spelling |
| SimpleVMM | VMM library included from one file; calls without parentheses and format mismatches reported | 170 | same except Windows spelling |
| Tnoc | Network-on-chip RTL with many files, packages and a command-line top module | 0 | same log |
| UnitAmiqEth | UVM and OVM packages for an Ethernet verification library, with many include directories | 200 | same except Windows spelling |
| UVMNestedSeq | UVM testbench with nested sequences, several testbench files and duplicate package and module definitions | 143 | same except Windows spelling |
| UVMSwitch | UVM testbench for a network switch design with interface and top files | 138 | same except Windows spelling |
| VpiWalks/VpiWalksScr1 | VPI and listener walks over the compiled SCR1 RISC-V core, compared for agreement | 5 | same log |
| VpiWalks/VpiWalksUVM | VPI and listener walks over a compiled small UVM testbench, compared for agreement | 2,350 | same except Windows spelling |
| wav-lpddr-hw/verif/run/Lpddr | LPDDR hardware verification project started by a shell script; never run | - | not run |
| xgate/Xgate | Large gate-level netlist with escaped identifiers and a cell library given with -v | 1 | same log |
| YosysBoom/YosysSmallBoom | Very large generated SmallBoom core netlist in one file, compiled as a file unit | 0 | same log |
| YosysCam | Two content-addressable memories including the same file; duplicate priority encoder definition reported | 1 | same log |
| YosysDsp | Digital filter designs; missing include files and multiply defined modules reported | 8 | same log |
| YosysEth | UDP stack wrapper whose included Ethernet source files are missing; include errors reported | 20 | same log |
| YosysIce40 | Three iCE40 designs each defining module top; multiply defined modules and redeclared ports reported | 48 | same log |
| YosysMarlann | Marlann compute pipeline module with parameterized memories and many staged registers | 0 | same log |
| YosysOpenSparc | Very large OpenSPARC T2 design in one file, compiled with -nocomp | 0 | same except Windows spelling |
| YosysRiscv | RISC-V 64-bit shifter and bit extract modules using ifdef options and casez | 0 | same log |
| YosysSmall | Small DSP designs and testbenches, two testbenches defining module tb; duplicate definition reported | 1 | same log |
| YosysVerx | Generated VexRiscv core netlist with many macros, compiled as a file unit | 0 | same log |

## 4. Google tests that no chapter report counts

| Group | Tests | With a C++ program | Cases passed | Cases skipped | Tests with an error message | What it is for |
|---|---|---|---|---|---|---|
| Google/generic | 259 | 171 | 1,525 | 14 | 60 | Snippets of basic constructs, by folder: class 65, member 57, number 56, typedef 29, desc 19, preproc 13, iface 11, empty 6, enum 1, struct 1, union 1. Most errors come from names that a snippet uses but does not declare. |
| Google/generated | 14 | 14 | 148 | 13 | 0 | Generated files: assignment_op 13, swerv 1. The skipped cases of assignment_op need a simulation. The file of swerv holds only a comment, so no design is compiled. |
| Google/testbenches | 11 | 2 | 10 | 2 | 11 | UVM testbenches for one feature or a few together: agent, driver, monitor, scoreboard, sequence, run_test, or a read of the resource database. All errors are in the files of the UVM library (section 9). |
| Google/sanity | 1 | 0 | 0 | 0 | 1 | A file with a deliberate syntax error, to show that HLC reports it |
| 24.7--program_exit_outside_program | 1 | 0 | 0 | 0 | 0 | A `$exit` call outside a program block (24.7); the other chapter 24 tests have a C++ program now |

## 5. Tests that repeat another test

365 groups of tests, 925 tests in all, compile exactly the same source files. In 101 of the groups, 362 tests, the options are the same too, so these tests add nothing to each other except their stored log.

| Tests | What they repeat |
|---|---|
| 231 of the 253 Yosys tests | The same source as a YosysTestSuite test |
| 23 of the 23 Sky130Udp tests | The same source as a test of Sky130Cell/models |
| 330 of the 668 YosysTests tests | The same files and options as at least one other YosysTests test: the tests differ only in the Yosys script, which HLC does not read |
| 21 CmdArgs and 10 ParamLine tests | The same small file as other tests of their family, with other options: that is their purpose |
| The other 310 tests | 254 are the YosysTestSuite and Sky130Cell tests that the Yosys and Sky130Udp tests above repeat. The other 56 are pairs and small groups in Verilator, Icarus, YosysTestSuite and the tests written for HLC. |

## 6. Known gaps: the skipped cases

A skipped case names something HLC does not do yet, or something only a simulator can show. The 235 skipped cases outside the chapters are in 138 programs. 13 need a simulation, 42 are not gaps on a second look, and 180 are known gaps.

**Are the skips still needed?** The cases were run once more with their skips switched off. 8 cases pass now, so their skips can be removed.

| Result with the skip off | Known gaps | Not a gap | Need a simulation | All |
|---|---|---|---|---|
| Fails | 163 | 17 | 13 | 193 |
| Passes | 0 | 8 | 0 | 8 |
| The skip stands under a condition, which still holds | 15 | 4 | 0 | 19 |
| Nothing is checked behind the skip | 2 | 13 | 0 | 15 |
| All | 180 | 42 | 13 | 235 |

### Known gaps by kind

| Kind of gap | Cases | Fail with the skip off | In no chapter report | What HLC does |
|---|---|---|---|---|
| Rule violation not reported | 69 | 68 | 21 | HLC accepts code that the standard forbids |
| Implicit nets | 26 | 26 | 0 | HLC does not create or list the net that an undeclared name in a port connection or assignment declares (6.10) |
| Generate blocks: selection and names | 21 | 7 | 0 | HLC does not choose between generate branches, or gives the blocks no name (27) |
| Property, type or link missing or wrong in the model | 18 | 18 | 8 | HLC leaves a property out of its model or gives it a wrong value |
| Needs elaboration or evaluation | 12 | 11 | 7 | HLC leaves a value or a link that only elaboration gives |
| False error on legal code | 11 | 11 | 1 | HLC reports an error for legal code |
| Preprocessor and time units | 9 | 8 | 7 | HLC misses rules on time units (3.14) and directives |
| Undeclared name or type not reported as an error | 8 | 8 | 8 | HLC gives no error for a name that is declared nowhere |
| Library maps and configurations | 6 | 6 | 6 | HLC does not apply parts of clause 33 |
| All known gaps | 180 | 163 | 58 | See the next table for those in no chapter report |

### Gaps that no chapter report mentions

The matching of gaps with the chapter reports was done by reading (interpretation). A row marked "no explicit sentence" is about a rule that the standard implies but does not state.

| Clause | What HLC does | Tests | Skipped cases | With the skip off |
|---|---|---|---|---|
| 3.13 | Does not report a net declared twice in the same scope | Interconnect | 1 | fails |
| 3.13 | Does not report a variable and a parameter with the same name declared in one module | DefaultAssign | 1 | fails |
| 3.14 | Accepts a timeprecision coarser than the time unit inherited from the enclosing module | Timescale | 1 | fails |
| 3.14 | Accepts a timeunit magnitude other than 1, 10 or 100, such as 3ns or 1.5ns | Timescale | 1 | fails |
| 3.14 | Stores a time unit of 1s as 10^0, the same value as no time unit, so 1s reads as unset | Timescale | 1 | nothing checked |
| 3.14.2.2 | Accepts a compilation-unit timeunit declaration that follows a module | Timescale | 1 | fails |
| 3.14.2.3 | Reports only a warning when some design elements specify a time unit and others do not | 3--error_rules, Timescale | 2 | fails |
| 5.12 | Attaches an attribute written before a non-ANSI port declaration to the variable it declares, not to the port | ModPortTest | 1 | fails |
| 6.5 | Only warns about an undeclared name in the argument of a method call on an undeclared object | DoWhile | 1 | fails |
| 6.6 | Reports a declared wire as an undefined variable and leaves the reference unbound | YosysIce40 | 1 | fails |
| 6.18 | Does not report an error for a data type name declared nowhere, such as uvm_object_wrapper | PackageDpi | 1 | fails |
| 6.20.1 | Reports no error for a circular chain of parameter values, as in P3 = P1, P2 = P3, P1 = P2 (no explicit sentence) | LoopParamOver | 1 | fails |
| 6.20.1 | Reports no error for a parameter whose value depends on itself, as in parameter P2 = P1 + P2 (no explicit sentence) | LoopParamOver | 1 | fails |
| 6.20.1 | Reports no error for two parameters whose values depend on each other, as in P1 = P2 and P2 = P1 (no explicit sentence) | LoopParam | 1 | fails |
| 6.20.5 | Leaves specparams declared in a specify block out of the module's specparam list | specify.v, specify | 2 | fails |
| 8.15 | Does not report super used in a class that extends no class | class_member_test_52 | 1 | fails |
| 8.21 | Accepts a pure virtual method declared in a class that is not virtual (no explicit sentence) | class_member_test_5 | 1 | fails |
| 8.24 | Does not report an extern method prototype that has no out-of-block body (no explicit sentence) | class_test_35 | 1 | fails |
| 8.24 | Does not report an out-of-block constructor declaration that has no matching extern prototype in the class | ExtendClassMember | 1 | nothing checked |
| 10.2 | Accepts a variable index as a bit-select on the left side of a continuous assignment, where only constant selects are allowed | 10--error_rules | 1 | fails |
| 10.9.2 | Only warns that a member key of a structure assignment pattern names no member, instead of reporting an error | ParamNoDefault | 1 | fails |
| 16.6 | Accepts a call from a concurrent assertion to a static function that keeps state between calls | 16--error_rules | 1 | fails |
| 16.6 | Accepts a sequence match item that assigns or increments a variable that is not local to the sequence | sequence14, sequence5 | 2 | fails |
| 16.8 | Accepts $ as the actual of a sequence formal that is used as an ordinary operand instead of a delay bound | 16--error_rules | 1 | fails |
| 16.8.1 | Accepts a sequence-typed formal used as the operand of a goto repetition | 16--error_rules | 1 | fails |
| 16.14.2 | Keeps dist in a sequence expression as a distribution instead of an inside operation; the conversion needs elaboration | sequence15 | 6 | fails |
| 18.4 | Accepts a constraint on the size of an associative array | 18--error_rules | 1 | fails |
| 18.5.4 | Accepts an expression such as a + b in the list of a unique constraint | 18--error_rules | 1 | fails |
| 18.5.11 | Accepts a function called from a constraint that calls constraint_mode on another constraint | 18--error_rules | 1 | fails |
| 19.5.1.2 | Accepts a coverpoint label of the same covergroup in the set expression of a bin | 19--error_rules | 1 | fails |
| 20.11 | Accepts an $assertcontrol control type that is not one of the values 1 to 11 | 20--error_rules | 1 | fails |
| 21.7.3.1 | Accepts a one-argument $dumpports call whose argument is a file name, not a module scope | 21--error_rules | 1 | fails |
| 23.3.2 | Leaves the instance of module A2 unbound although a macro defines A2 just as it defines the bound module A1 | flatten_tb_v | 1 | fails |
| 23.8.1 | Only warns about a call of a task or function that is declared nowhere (no explicit sentence) | iface_class_test_8, class_member_test_51, HierPathTfArg, ProcForLoop | 4 | fails |
| 26.3 | Only warns about a reference to a package that is declared nowhere | iface_class_test_8, class_member_test_23 | 2 | fails |
| 33.2.1 | Does not list the cells of a library | LibraryIntercon | 1 | fails |
| 33.3.1 | Does not list the source files of a library whose file path spec names a file | LibraryIntercon | 1 | fails |
| 33.4.1.2 | Records the liblist clause of a configuration rule, but not its selection clause `default` | LibraryIntercon | 2 | fails |
| 33.4.1.5 | Does not bind an instance array to the module of the first library of a configuration liblist | LibraryIntercon | 2 | fails |
| 37.19 | Represents an indexed element on the left side of an assignment, as in `out[i] = 5`, as a bit select, not as a variable select | FuncRetArray, FuncSideEffect, FuncStruct | 3 | fails |
| 37.41 | Does not set the function type of a function that returns integer | LateBindingFuncArg | 1 | fails |
| 37.42 | Represents the argument of a system task call as a named argument instead of as the argument expression | class_test_30 | 1 | fails |

The two cases for clause 26.3 are exceptions to a row that the chapter 26 report marks Supported.

### Skips to look at again

In these 23 cases the reason given for the skip, or the check itself, does not fit what HLC does. The skips of the first 8 can be removed now, because the cases pass. The others need a new check.

| Test | Case | What HLC does | With the skip off |
|---|---|---|---|
| MultiPort | PortBInheritsInputVariableType | Gives port b the type of port a in `input variable_type a, b`; the skip reason only says "Need to confirm" | passes |
| MultiPort | NetBIsWireOfVariableType | Gives port b the type of port a in `input variable_type a, b`; the skip reason only says "Need to confirm" | passes |
| PackageHierRef | ImportFromUndeclaredPackageBugIsReportedAsError | Reports `[ERR:CP3036] Package "bug" is not defined.`; the skip reason is out of date | passes |
| PackageParam | UndeclaredLcStateWidthIsReportedAsError | Reports the undeclared name: `[ERR:CP3030] "LcStateWidth" is not declared.`; the skip reason is out of date | passes |
| PackageParam | ImportFromUndeclaredPrimUtilPkgIsReportedAsError | Reports `[ERR:CP3036] Package "prim_util_pkg" is not defined.`; the skip reason is out of date | passes |
| PackageValue | UndeclaredNamesAreReportedAsErrors | Reports the undeclared names: `[ERR:CP3030] "state_q" is not declared.` and three more; the skip reason is out of date | passes |
| PackageVar | UndeclaredDataReferencesAreReportedAsErrors | Reports the undeclared names: `[ERR:CP3030] "ovm_default_printer" is not declared.` and `[ERR:CP3030] "OVM_PRINT" is not declared.`; the skip reason is out of date | passes |
| PackedArrayHierPath | UndeclaredTypeFpFormatEIsReportedAsError | Reports the undeclared type: `[ERR:CP3032] Type "fp_format_e" is not defined.`; the skip reason is out of date | passes |
| DataAttrib | ModuleHasNoAttributes | Attaches `(* preserve *)` to my_reg1 and my_reg2, with the value 1, and nothing to the module; the skip reason is out of date | nothing checked |
| DataAttrib | MyReg1HasPreserveFlagAttribute | Attaches `(* preserve *)` to my_reg1 and my_reg2, with the value 1, and nothing to the module; the skip reason is out of date | nothing checked |
| DataAttrib | MyReg2HasPreserveFlagAttribute | Attaches `(* preserve *)` to my_reg1 and my_reg2, with the value 1, and nothing to the module; the skip reason is out of date | nothing checked |
| DollarBitsUnary | BitsArgumentOfSelectRangeIsBitNegOfDrQ | Builds the select as a part-select with `$bits(~dr_q) - 1` in its range; the case looks for an operation | condition still holds |
| DollarRoot | UnresolvableRootTbReferenceFailsToBindInTestProgram1 | Reports `[WRN:DV4830] Cannot resolve "tb".` at column 19, where the name stands; the case looks at column 15 | condition still holds |
| Escape | EscapedInstanceNameHasBackslashStripped | Records the instance as an instance reference with the name g_datapath:0:g_io, without the backslash; the case looks only at module instances | condition still holds |
| Escape | EscapedInstanceNameDoesNotContainBackslash | Records the instance as an instance reference with the name g_datapath:0:g_io, without the backslash; the case looks only at module instances | condition still holds |
| ForeachFunction | ForeachIndexCountExceedsArrayRank | Reports the extra loop variable: `[ERR:CP3367] Invalid loop variable "i".`; the skip reason is out of date | nothing checked |
| GenScopeFullName | GenForFullNameIsHierarchicalPath | Gives the generate block the full name dut.gen_modules; the skip reason is out of date | nothing checked |
| class_test_49 | ParameterMDefaultDecompiles | Gives the operation the text `f(glb::arr[N]) + 1`; the skip reason is out of date, but the case looks for the text on a constant | fails |
| iface_class_test_5 | ReportsUndefinedPackageAndBaseClass | Reports the undeclared package and class as undefined base classes: `[ERR:CP3034] Base class "pkg1::base1" of class "base_ic" is not defined.` | fails |
| class_member_test_1 | UndefinedInterfaceIntfIsReported | Reports the undeclared interface name as an undefined class: `[ERR:CP3033] Class "intf" is not defined.` | fails |
| Checker | CheckerHasRandVariables | Reports a syntax error for `randc` on a checker variable, as the grammar in 17.2 requires; the case expects a randc variable | fails |
| NetType | MyRealInDutBindsWithoutError | The test body is empty and checks nothing; the duplicate declaration of nettype my_real is already reported | nothing checked |
| PortWildcard | RstLIsConnectedByTheWildcard | Rightly rejects `input logic rst_l;` in a module with an empty port list: `[ERR:CP3183] Port "rst_l" is declared but is not in the port list.`; the skip reason calls the declaration legal | fails |

Four of the known gaps differ from a chapter 23 row marked Supported: the row tests another form of the rule.

| Tests | What HLC does | What the chapter 23 report covers |
|---|---|---|
| pmux2shiftx.v (Yosys), pmux2shiftx (YosysTestSuite) | Reports nothing for a name declared twice in one ANSI list, `input [9:0] A, B, C, D, D` | A repeated explicit port name `.p`, and a repeated name in a non-ANSI port list (23.2.2.1, 23.2.2.2). The chapter 25 report has this defect (BUG-13). |
| map_cmp.v, opt_expr_cmp.v (Yosys) | Reports the port as missing from the port list, but not its illegal initial value, for `output o1_1 = 4'b0000 > a;` in a non-ANSI module | An initial value on an ANSI output net port (23.2.2.2) |

## 7. Test infrastructure

These files run, compare or measure the tests; they are not tests themselves.

| File | What it is for |
|---|---|
| scripts/regression.py | Runs HLC and its database reduction tool on every command file, several at once, and compares the statistics of each log with the stored one. Its result PASS does not mean identical text. |
| scripts/log_compare.py, scripts/log_parser.py | Remove run-to-run noise from a log; split a log into its messages |
| scripts/reducer.py | Runs the database reduction tool alone on the results of a regression |
| scripts/coverage.py | Writes the coverage section of the logs: the share of the source text of a design, without comments and reserved keywords, that the HLDB model accounts for. Needs the Python module of HLDB. |
| scripts/summarize.py | Reads the result files of a regression on the build servers and collects its errors, warnings, statistics and reduction results in summary files |
| scripts/event_coverage.py | Reports which HLC messages the logs hold and which of them a C++ program checks |
| scripts/pr_event_check.py | Checks every message of a regression run against the C++ program of its test |
| scripts/unskip.py | Finds the `GTEST_SKIP()` calls that are no longer needed |
| scripts/shard_tests.py, collect_modified.py, extract.py, extract_all.py, ci_context.py | Helpers for the build servers: split the programs over machines, collect the changed logs, unpack the results, record the run |
| scripts/check_ast_staged.py | Reports staged files with changes inside AST debug blocks |
| scripts/utils.py | Functions the other scripts share |
| scripts/blacklisted.py | The tests that are never run: SimpleParserTest/SimpleParserTestCache and wav-lpddr-hw/verif/run/Lpddr |
| scripts/filter.lst | A list of 42 tests for a shortened run by hand. The workflows for pull requests and for unneeded skips write their own list over it. |
| scripts/valgrind.lst | The 50 large designs of the memory check |
| scripts/event_blacklist.txt, ignored_events.txt | Tests, source files and messages that the message report leaves out |
| scripts/reserved_keywords.txt | The 248 reserved keywords that coverage.py removes from the source text |
| .github/workflows/pr.yml | Runs on each pull request: the tests of the changed files |
| .github/workflows/hlc.yml | Started by hand: the full regression, all C++ programs, and a summary with the message report |
| .github/workflows/valgrind.yml, unskip.yml | Started by hand: the memory check, and a pull request that removes unneeded skips |
| .github/workflows/coverage-pages.yml, docs/coverage | The chapter reports, their repros, and the workflow that publishes them as web pages |
| docs/coverage/tools | covsite.py builds and checks the web pages, repros.py runs the repros again, new_tests.py lists the tests added since a report, update_events.py updates the quoted messages, draft_issues.py drafts issues from the findings |
| CMakeLists.txt, include/davtests, third_party/googletest | Build one program from each `test_*.cpp`; the shared header; the C++ test framework |
| .claude | Guides for writing tests, the list of skipped tests, an overview of HLC and HLDB, and the skill that writes the chapter reports |
| requirements.txt, scripts/scripts.pyproj, scripts/scripts.sln, .clang-format, .clang-tidy, .gitmodules | The Python packages of the scripts, a Visual Studio project for them, the format and check rules for C++ files, and the link to the C++ test framework |
| third_party/UVM | Verification libraries. The tests compile UVM 1800.2-2017 1.0, UVM 1.2, OVM 2.1.2, VMM 1.1.1a, SVAUnit and SVUnit; no test uses UVM 1.1d or the second folder of SVAUnit (section 8). |

## 8. Source files no test uses

tests and third_party/UVM hold 29,311 files, 16,698 of them SystemVerilog or Verilog. HLC reads 11,161 of the 16,698 when all tests run; 5,537 are never read. Most of the unread files belong to imported projects that are only partly compiled.

**Folders of which no test reads a single file**

| Folder | SystemVerilog files | What it is |
|---|---|---|
| third_party/UVM/uvm-1.1d | 450 | UVM 1.1d; the tests use UVM 1.2 or 1800.2-2017 |
| tests/Earlgrey_nexysvideo | 413 | An FPGA design. Its test names the files outside its working folder, so HLC reports them as missing (section 3). |
| tests/wav-lpddr-hw | 296 | An LPDDR memory interface project. Its only test starts a shell script and is never run. |
| third_party/UVM/svaunit_cp | 33 | A second folder of SVAUnit; the tests use third_party/UVM/svaunit |
| tests/MiniAmiq | 12 | A UVM example. Its command file compiles only the UVM and SVAUnit packages, none of the files here. |
| tests/BlackParrotExpon | 1 | One module, `vcache_profiler`; no command file names it |
| tests/BuildOVMPkg | 0 | One old command-line file; the test of this name compiles only the OVM package |
| tests/TestInstall | 0 | A CMake project and a Makefile for a small program whose source is not in davtests, so it cannot be built here |

**Partly used projects.** The table lists every folder with 20 or more unread SystemVerilog files.

| Folder | SystemVerilog files | Read by a test | Never read |
|---|---|---|---|
| tests/black-parrot-2024 | 1,003 | 334 | 669 |
| tests/Opentitan | 768 | 180 | 588 |
| tests/black-parrot | 872 | 355 | 517 |
| tests/cva6 | 598 | 224 | 374 |
| third_party/UVM/uvm-1.2 | 474 | 143 | 331 |
| tests/oh | 411 | 139 | 272 |
| tests/ariane | 468 | 197 | 271 |
| tests/Ibex | 341 | 85 | 256 |
| tests/IncompTitan | 398 | 158 | 240 |
| third_party/UVM/vmm-1.1.1a | 249 | 28 | 221 |
| tests/Tnoc | 228 | 46 | 182 |
| third_party/UVM/ovm-2.1.2 | 171 | 99 | 72 |
| tests/Rsd | 208 | 150 | 58 |
| tests/AmiqEth | 84 | 45 | 39 |
| tests/YosysBigSim | 127 | 97 | 30 |
| tests/rggen | 43 | 20 | 23 |

The C and C++ files under tests belong to the imported testbenches, and no test compiles them. The exception is 14 files with the ending .h, such as tests/UtdSV/sys.h: they hold Verilog code that tests read with an include directive. They are not among the 16,698 SystemVerilog files.

## 9. Results

### Golden logs

| Result | Outside the chapter reports | Chapter tests | All tests |
|---|---|---|---|
| Same log | 4,772 | 1,521 | 6,293 |
| Same except Windows spelling | 82 | 117 | 199 |
| Different log | 3 | 0 | 3 |
| Not run | 2 | 0 | 2 |
| All | 4,859 | 1,638 | 6,497 |

davtests' own regression.py reports PASS for every test that ran, except the two that end with a stack overflow, because it compares only statistics. The three tests with a different log:

| Test | What differs |
|---|---|
| Verilator/t_if_deep | HLC on Windows stops with exit code 0xC00000FD, a stack overflow, on a chain of nested if statements. The stored Linux log shows a normal end. |
| Verilator/t_math_cond_huge | HLC on Windows stops with exit code 0xC00000FD, a stack overflow, on a chain of nested `?:` operators. The stored Linux log shows a normal end. |
| FileListWithCompressed | The command file names a compressed file, dut.sv.gz. HLC reads its bytes as text on both systems and gives the same syntax error, but prints another syntax tree. |

**How deep is too deep?** In a small repro, HLC on Windows compiles up to 133 nested `?:` operators or if statements and overflows at 134. An else-if chain works up to 134 and overflows at 135, or at 134 when the syntax tree is printed. Of the 6,495 tests that ran, only t_if_deep and t_math_cond_huge overflow the stack.

**Exit codes.** The table counts all 6,495 tests that ran, chapter tests included.

| Exit code of HLC | Meaning | Tests |
|---|---|---|
| 0 | No error | 4,645 |
| 4 | Errors | 1,469 |
| 3 | Syntax errors only | 215 |
| 7 | Syntax errors and other errors | 141 |
| 1 | A fatal error, or an error before compilation | 23 |
| 0xC00000FD | Stack overflow | 2 |

### C++ programs

| Programs | Outside the chapter reports | Chapter tests | All |
|---|---|---|---|
| Programs built and run | 908 | 1,638 | 2,546 |
| Cases passed | 7,723 | 12,551 | 20,274 |
| Cases failed | 0 | 0 | 0 |
| Cases skipped | 235 | 374 | 609 |

### Errors in the UVM library

146 tests get errors in the files of a UVM library, 117 of them chapter tests and 29 outside the chapter reports. 133 compile UVM 1800.2-2017 and 13 compile UVM 1.2. 128 of the 133 tests with UVM 1800.2-2017 get exactly 122 errors in the library.

102 of these 122 errors are of one kind, such as `[ERR:CP3382] The call to "get_depth" requires parentheses`. The chapter 16 report has them as BUG-28: the code is legal. The other 20 errors were not analysed there.

### Which HLC messages the tests check

scripts/event_coverage.py ran on the stored logs. It leaves out the 250 tests of scripts/event_blacklist.txt and the messages that davtests lists as ignored.

| Measure | Codes |
|---|---|
| Message codes that davtests counts | 343 |
| Seen in a log | 304 (88.6%) |
| Seen in a log and confirmed by a C++ program | 293 (85.4%) |
| Seen in a log, confirmed by no C++ program | 11 (3.2%) |
| Expected by a C++ program, seen in no log | 3 (0.9%) |
| Not seen anywhere | 36 (10.5%) |

**Messages that still need a test.** Each has its severity, number and the name the C++ programs use. Four messages of the measure are not in this list, because a C++ program does look for them. For MultiplyDefinedMacro, NetOnlyKeyword and UnsupportedKeywordList the program belongs to a left-out test. For IllegalZeroValue the program IllegalArraySize accepts this message or IllegalRange, which the measure does not count.

| Messages | Codes |
|---|---|
| Seen in a log, confirmed by no C++ program | ERR:4804 SetModelPropertyFailed, FTL:1216 OpenFileForWrite, FTL:1217 CannotCreateDirectory, INF:1060 SourceCacheRestored, INF:1061 AstCacheRestored, INF:1062 CacheRestored, INF:1700 ParsingLibraryFile, WRN:4803 InvalidAstNodeLocation |
| Expected by a C++ program, seen in no log | ERR:3038 UndefinedUserFunction, ERR:3402 InheritedNameConflict, ERR:3414 MissingImplementation |
| Not seen anywhere | ERR:1043 UnknownParameterCommand, ERR:1722 IllegalConfigParam, ERR:3021 UnsupportedExpr, ERR:3022 UnsupportedStmt, ERR:3023 UnsupportedType, ERR:3024 UnsupportedSignal, ERR:3047 UnknownStructMember, ERR:3049 IllegalImplicitNet, ERR:3060 UnresolvedHierPath, ERR:3101 IllegalDeclarationLocation, ERR:3161 OutOfRangeParamIndex, ERR:3164 TypeParamKindMismatch, ERR:3181 UnspecifiedPort, ERR:3192 UseInterfaceAsSignalType, ERR:3211 DissimilarNetTypes, ERR:3276 IllegalPackedDimension, ERR:3291 IllegalXZValue, ERR:3292 EnumValueOutOfRange, ERR:3294 DuplicateEnumValue, ERR:3347 UndefinedPatternKey, ERR:3349 UnmatchedFieldInPatternAssign, ERR:3384 ReturnValueVoidFunction, ERR:3400 IllegalBaseClass, ERR:3451 NonTemporalSequenceUse, ERR:4814 WrongObjectType, ERR:4815 WrongCoverageLine, ERR:4841 InvalidSelectName, NTE:1723 ConfigurationUsed, NTE:1724 ConfigurationIgnored, NTE:3162 EmptyParamOverride, WRN:1014 MacroRedefined, WRN:1725 UseClauseIgnored, WRN:3210 PortCoercedToInout, WRN:3212 NetTypeNotMerged, WRN:3361 UnexpectedProcedureBehavior |

## 10. Chapter programs that no chapter report describes

The chapter reports list the programs behind each requirement. 1,502 of the 1,638 chapter programs are named there, 39 elsewhere in the report, and 97 nowhere. All 97 pass or skip their cases. 62 of them, all for clause 28, were added on Dec 20 2026, after the chapter reports. The other 35 were already in the suite.

| Program | What it tests | Cases passed | Cases skipped | Errors HLC reports |
|---|---|---|---|---|
| 11.10--string_bit_array-sim | A string stored in a bit array | 7 | 1 | none |
| 11.3.6--assign_in_exp-sim | An assignment inside an expression | 9 | 1 | none |
| 11.3.6--assign_in_expr-sim | An assignment inside an expression | 8 | 1 | none |
| 11.4.12.1--nested_repl_op-sim | Nested replication operators | 9 | 1 | none |
| 11.4.12.1--repl_op-sim | The replication operator | 10 | 1 | none |
| 11.4.14.2--reorder_stream-sim | Reordering of a generic stream | 7 | 1 | none |
| 11.4.14.2--reorder_stream_byte-sim | Reordering of a generic stream by bytes | 8 | 1 | none |
| 11.4.2--unary_op_dec-sim | The -- operator | 8 | 1 | none |
| 11.4.2--unary_op_inc-sim | The ++ operator | 8 | 1 | none |
| 11.5.1--idx_neg_part_select-sim | An indexed part-select with -: | 7 | 1 | none |
| 11.5.1--idx_pos_part_select-sim | An indexed part-select with +: | 7 | 1 | none |
| 16.10--property-local-var-fail | Failing property with local variables | 6 | 0 | none |
| 16.10--property-local-var-uvm-fail | Failing property with local variables, in a UVM testbench | 7 | 0 | only in the UVM library |
| 16.10--sequence-local-var-fail | Failing sequence with local variables | 4 | 1 | none |
| 16.12--property-prec-uvm-fail | Failing property with a precondition, in a UVM testbench | 5 | 0 | only in the UVM library |
| 16.2--assume-uvm-fail | Failing assume statement, in a UVM testbench | 5 | 0 | only in the UVM library |
| 16.7--sequence-uvm-fail | Failing sequence, in a UVM testbench | 5 | 1 | only in the UVM library |
| 18.13.2--urandom_range_1 | $urandom_range(maxval, minval) called in a class method, in a UVM testbench | 36 | 0 | only in the UVM library |
| 18.13.2--urandom_range_2 | $urandom_range with the larger value second, in a UVM testbench | 36 | 0 | only in the UVM library |
| 18.17.2--if-else-production-statements_0 | An if-else statement in a randsequence code block, in a function | 6 | 0 | 1 |
| 18.17.2--if-else-production-statements_1 | An if-else statement in a randsequence code block, in a UVM testbench | 5 | 1 | only in the UVM library |
| 18.17.2--if-else-production-statements_3 | An if-else production statement of randsequence, in a UVM testbench | 5 | 1 | only in the UVM library |
| 18.17.3--case-production-statements_1 | A case production statement of randsequence, in a UVM testbench | 5 | 1 | only in the UVM library |
| 18.5.1--explicit-external-constraint_2 | An external constraint declared with extern, solved in a UVM testbench | 4 | 0 | only in the UVM library |
| 18.5.1--implicit-external-constraint_2 | An external constraint declared without extern, solved in a UVM testbench | 4 | 0 | only in the UVM library |
| non_ansi_same_input | A non-ANSI module header that repeats an input name | 5 | 0 | none |
| 25.3--if_typedef_item | An interface may declare a typedef and use it | 5 | 0 | none |
| 25.4--if_err_syntax_mixed_port_styles | ANSI port header combined with a port declaration in the body | 1 | 0 | 1 |
| 25.4--if_port_declared_twice_err | A non-ANSI interface port given two port declarations | 3 | 0 | 1 |
| 25.4--if_port_default_value | An interface input port with a default value left out at the instance | 6 | 0 | none |
| 25.4--if_port_vector | An interface with a vector input port | 4 | 0 | none |
| 25.5--mp_multiple_ports_one_module | One module with several modport ports and mixed ordinary ports | 4 | 0 | none |
| 25.9--if_virtual_modport_param_undeclared_err | An undeclared name in the parameter values of a virtual interface type through a modport | 1 | 0 | 1 |
| 26.3--pkg_call_binds_later_local | A function call binds to a function declared later in the same scope rather than to a wildcard-imported one | 2 | 0 | none |
| 28.11--assign_charge_strength_err | A charge strength (medium) on a continuous assignment | 1 | 0 | 1 |
| 28.11--charge_strength_on_gate_err | A charge strength (large) on an and gate | 1 | 0 | 1 |
| 28.11--charge_strength_on_wire_err | A charge strength on a wire net | 2 | 0 | 1 |
| 28.11--net_drive_strength | Drive strengths on net declaration assignments and continuous assignments | 5 | 0 | none |
| 28.12--ambiguous_strength_sources | Gate configurations of Figures 28-6, 28-9 and 28-16 that produce ambiguous strengths | 5 | 0 | none |
| 28.12--nettype_decl_strength_err | A nettype declaration with a drive strength | 1 | 0 | 1 |
| 28.12--udnt_assign_strength | Continuous assignments with drive strengths on nets of a user-defined nettype and of its alias | 5 | 0 | none |
| 28.12--udnt_decl_assign_driver_err | A net of a nettype without a resolution function driven by its declaration and by a continuous assignment | 3 | 0 | 1 |
| 28.12--udnt_decl_charge_strength_err | A net of a user-defined nettype declared with a charge strength | 1 | 0 | 1 |
| 28.12--udnt_decl_strength_err | A net of a user-defined nettype declared with a drive strength | 1 | 0 | 1 |
| 28.12--udnt_struct_drivers | The struct nettype example of 6.6.7 driven by continuous assignments with and without strengths | 6 | 0 | none |
| 28.12--udnt_unresolved_drivers_err | Two continuous assignments with strengths drive a net of a nettype without a resolution function | 3 | 0 | 1 |
| 28.12.1--fig28_3_unequal_strengths | Figure 28-3: pull1 with strong0 on a wire, and a supply1 driver on a trireg (large) net | 4 | 0 | none |
| 28.12.1--like_value_drivers | Drivers of like value and different strengths, and identical drivers, on wires | 5 | 0 | none |
| 28.12.1--uwire_unequal_drivers_err | uwire nets driven by two continuous assignments, and by two gates, of unequal strengths | 4 | 0 | 2 |
| 28.12.2--fig28_11_switch_network | The switch networks of Figure 28-11, and the supply0 variant of Figure 28-15 | 5 | 0 | none |
| 28.12.2--fig28_4_weak_x | The circuit of Figure 28-4: a weak 1 and a weak 0 driving one net | 3 | 0 | none |
| 28.12.2--fig28_6_bufif_x_control | The circuit of Figure 28-6: a bufif1 fed by St1 and a bufif0 fed by We0, both with control x | 4 | 0 | none |
| 28.12.3--fig28_20_rule_b | A strong L (bufif0 with control x) combined with an unambiguous St0, as in Figure 28-20 | 3 | 0 | none |
| 28.12.3--fig28_22_pull_h_medium | A pull H (bufif1 with control x) on a trireg net with medium charge, as in Figure 28-22 | 4 | 0 | none |
| 28.12.3--fig28_23_strong_h_pull0 | A strong H (bufif1 with control x) combined with an unambiguous Pu0, as in Figure 28-23 | 3 | 0 | none |
| 28.12.4--fig28_24_wired_assigns | The signals of Figure 28-24, St0 and St1, on wand, triand, wor and trior nets | 2 | 0 | none |
| 28.12.4--wired_charge_strength_err | wand and trior nets declared with a charge strength | 4 | 0 | 2 |
| 28.12.4--wired_mixed_drivers | Wired nets driven with the same strength by a gate and a continuous assignment | 3 | 0 | none |
| 28.12.4--wired_nets | triand, wand, trior and wor nets driven by two gates each | 3 | 0 | none |
| 28.13--mos_pass_strengths | nmos, pmos and cmos switches passing strong, pull, weak and small charge data signals | 4 | 0 | none |
| 28.13--mos_supply_to_strong | nmos, pmos and cmos switches whose data inputs are supply0 and supply1 nets | 4 | 0 | none |
| 28.13--pmos_strength_err | A pmos switch declared with a drive strength | 1 | 0 | 3 |
| 28.13--tran_pass_strengths | tran, tranif1 and tranif0 switches passing pull, weak and large charge signals | 4 | 0 | none |
| 28.13--tran_strength_err | A tran switch declared with a drive strength | 1 | 0 | 3 |
| 28.13--tran_supply_to_strong | tran, tranif1 and tranif0 switches connecting supply nets to wires | 3 | 0 | none |
| 28.14--rcmos_inputs | rcmos switches passing a supply net and a pull-driven wire | 3 | 0 | none |
| 28.14--rmos_charge_inputs | rnmos and rpmos switches whose data inputs are trireg nets of large, medium and small charge | 3 | 0 | none |
| 28.14--rmos_drive_inputs | rnmos and rpmos switches whose data inputs carry each driving strength and high impedance | 4 | 0 | none |
| 28.14--rpmos_strength_err | An rpmos switch declared with a drive strength | 1 | 0 | 3 |
| 28.14--rtran_chain | A chain of rtran, rtranif1 and rtranif0 switches from a supply net, ending on a bit-select | 4 | 0 | none |
| 28.14--rtranif0_strength_err | An rtranif0 switch declared with a drive strength | 1 | 0 | 3 |
| 28.15--strength_net_vectors | Vector, signed and list declarations of tri0, tri1, supply0 and supply1 nets | 3 | 0 | none |
| 28.15--trireg_drive_and_charge_err | A trireg declared with both a charge strength and a drive strength | 1 | 0 | 1 |
| 28.15.1--tri_pull_data_type_err | tri0 and tri1 nets declared with a real and a 2-state data type | 4 | 0 | 2 |
| 28.15.1--tri_pull_equivalents | tri0 and tri1 nets beside wires with pulldown/pullup sources and pull-strength assignments | 4 | 0 | none |
| 28.15.1--tri_pull_overriding_sources | Three-state gates, a switch and a part-select assignment driving tri0 and tri1 nets | 4 | 0 | none |
| 28.15.1--tri_pull_ports | tri0 and tri1 ports, one of them left unconnected by the parent | 4 | 0 | none |
| 28.15.2--trireg_port_charge_err | An ANSI trireg port declared with a charge strength | 1 | 0 | 1 |
| 28.15.3--supply_net_ports | supply0 and supply1 nets as ports and as connections to instances | 3 | 0 | none |
| 28.15.3--supply_net_selects | Bits and parts of supply0 and supply1 vectors used as gate and assignment inputs | 4 | 0 | none |
| 28.16--assign_four_delays_err | A continuous assignment with four delay values | 1 | 0 | 1 |
| 28.16--delayed_net_drivers | A tri net with a net delay driven by gates and a continuous assignment with delays of their own | 4 | 0 | none |
| 28.16--gate_array_delays | Arrays of gates declared with rise and fall delays and with min:typ:max delays | 3 | 0 | none |
| 28.16.1--mintypmax_procedural | min:typ:max values in intra-assignment delays and in a delay control of a null statement | 3 | 0 | none |
| 28.16.2--trireg_drivers_off | trireg nets whose drivers turn off, and a trireg with no driver | 5 | 0 | none |
| 28.16.2--trireg_force_z | A trireg net with a charge decay time forced to z and released | 3 | 0 | none |
| 28.16.2.1--decay_ends_by_driver | A charge decay ended by the driver turning on again and propagating an x | 4 | 0 | none |
| 28.16.2.1--decay_ends_by_time | A charge decay that runs for the full charge decay time | 4 | 0 | none |
| 28.3--primitive_instance_array | Arrays of gates, switches and user-defined primitives and their connections | 7 | 0 | none |
| 28.3.1--gate_in_interface_err | An and gate declared inside an interface | 1 | 0 | 1 |
| 28.3.2--strength_highz_orders | highz0 and highz1 in all four allowed orders on buf, not, three-state and n-input gates | 3 | 0 | none |
| 28.3.2--strength_on_array | A drive strength on arrays of gate instances and on a list mixing an array and a single gate | 5 | 0 | none |
| 28.3.3--delay_expr_no_parens_err | An expression delay of an and gate written without parentheses | 1 | 0 | 1 |
| 28.3.5--gate_array_dup_name_err | One instance identifier used with two ranges | 2 | 0 | 1 |
| 28.3.6--array_conn_widths | Array terminals given by part-selects, concatenations and expressions shared by every instance | 5 | 1 | none |
| 28.3.6--gate_array_connections | Terminal and port connections of arrays of gate and module instances (LRM Examples 2-4) | 10 | 1 | none |
| 28.8--tran_net_kinds | Bidirectional switches between nets of different built-in net types | 4 | 0 | none |

## 11. Changes since the report of Dec 22 2026

That report used HLC built Dec 11 2026 and the suite of Dec 18 (commit 87f90e9f3); its C++ programs came from commit bd6dd7023.

| Item | Dec 22 2026 | Now | Why |
|---|---|---|---|
| Tests | 6,317 | 6,497 | 185 new tests, 181 of them for clause 28, and 5 removed (four BlackBox tests and CmdArgs/SplitBad, for options HLC no longer has). Five more tests got a new name. |
| Tests in no chapter report | 4,951 | 4,859 | The chapter tests grew from 1,366 to 1,638: 181 new clause 28 tests, 71 clause 24 tests that have a C++ program now, and 20 newer programs of other chapters |
| Tests outside the reports with a C++ program | 784 | 907 | New programs for Yosys, Zachjs, YosysTestSuite, Google/generic, YosysTests, Icarus and others |
| Outside the reports, logs that differ | 88 with other messages, 1,515 with other text | 3 | The installed HLC now belongs to the suite; the old one was built before the logs were stored again |
| C++ programs outside the reports that fail or do not build | 9 fail, 6 do not build | none | The installed HLC now belongs to the suite |
| HLC messages confirmed by a C++ program | 258 of 283 (91.2%) | 293 of 343 (85.4%) | HLC defines 60 more messages |
| Folders no test reads | 4 | 8 | tests/MiniAmiq is new in the list. The old report missed tests/Earlgrey_nexysvideo, tests/wav-lpddr-hw and tests/BuildOVMPkg. |

**Corrections to the old report**

- It said that "Same log" meant equal text. It meant the PASS of regression.py, which compares only statistics. This report compares the full text.
- It counted source files as read when an include directive named a file of the same name in another folder. This report uses the exact files HLC lists in its syntax trees.
- It called Google/generated/swerv a processor design. The file of this test holds only a comment.
- It called Google/sanity a minimal check that HLC runs. The test checks that HLC reports a deliberate syntax error.
- It listed 72 clause 24 tests and 19 newer chapter programs here. All but one belong to the chapter tests now; section 10 lists the chapter programs that no report describes.

## 12. What is not checked, and open items

**What this report does not check**

- A stored log that is reproduced shows that HLC behaves as before, not that it follows the standard. 3,952 of the 4,859 tests have only a stored log.
- The errors HLC reports in the suites were sorted by message. Only the syntax errors of Verilator and Zachjs were looked at test by test, so more errors on legal code are possible.
- The tests outside the chapters are not mapped to the requirements of the standard. The CSV file names the main clause of the tests written for HLC (interpretation).
- HLC was not run on Linux for this report. The stored logs stand for its results there.

**Open items**

- Fix the stack overflow on Windows for deep nesting, or give HLC a larger stack there.
- Correct the six kinds of errors on legal code and the form feed of section 2, and add them to the reports of chapters 5, 22 and 23.
- Add -sverilog to the command files of the 28 Verilator tests of section 2.
- Let the command file of Earlgrey_nexysvideo name the parent folder with -wd, so that HLC finds its sources.
- Remove the 8 skips of section 6 whose cases pass now, and look again at the other 15 skips whose reason does not fit.
- Add the 58 gaps of section 6 to the reports of their chapters.
- Describe the 97 programs of section 10 in the reports of chapters 11, 16, 18, 23, 25, 26 and 28.
- Decide whether the repeated tests of section 5 are worth their run time.
- Decide whether to keep the folders no test reads (section 8), and let MiniAmiq compile its own files.
- Find out whether the other _bad tests of Verilator break a rule of the standard that HLC should report.
