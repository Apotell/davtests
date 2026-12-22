## Scope and method

Every result in this report comes from a build log, run log, model dump or repro produced on Windows 11 on 2026-12-18; nothing else is reported, and anything not backed by a log is marked UNVERIFIED. Only Windows results are reported. The requirements come from the IEEE 1800-2023 text of Clause 21; the coverage sheet was used for topic names only.

| Item | Value |
|---|---|
| Product under test | HLC 1.84 (`VERSION: 1.84` in every run log), install `D:\Apotelle\davtests\build` |
| Test suite | davtests at commit bd6dd7023 (2026-12-14), folder `hlc/Google/chapter-21`: 29 test programs, 374 test cases |
| Newer commits not built | origin/master has newer commits (13c9dcbec, 2026-12-18) that change 2 files of this chapter: the test sources of 21.2--monitor and 21.2--strobe (one line each, the type of a helper parameter). They were not built, because they may need a newer HLC; the report stays on bd6dd7023 and HLC 1.84 |
| Fixtures | `tests/Google/chapter-21`: 29 SystemVerilog files, each compiled by its test's `.hlc` command file with `-timescale=1ns/1ns -d ast -d db -nobuiltin` (OBS-2). Each fixture calls one task or function, or a few of the same family, in an initial block, a final block or an always block; four of them also hold a 6.21 error that their tests expect (OBS-1) |
| Standard | IEEE 1800-2023, Clause 21 "Input/output system tasks and system functions" (pages 654-703) |
| Coverage sheet | A reference for topic names only; it may be out of date |
| Build | CMake + Ninja, clang++ (LLVM), RelWithDebInfo: 29 of 29 programs built, 0 errors |
| Run | Each program started directly from its own test folder, one at a time, HLC `bin` and `lib` on PATH; gtest XML and full console output kept |
| Evidence folder | `D:\Apotelle\davtests\out\coverage-report\chapter-21\` (run snapshot `runs/20261218-183102`, 20 repros in `repro/`, the clause map in `clause_map.json`) |

**Clause numbers.** The programs are named after the subclause that introduces their call. This report counts each under the IEEE 1800-2023 subclause that holds the syntax of the call it models, through `clause_map.json`: the 4 programs 21.2--display, 21.2--display-boh, 21.2--write and 21.2--write-boh under 21.2.1, 21.2--strobe under 21.2.2 and 21.2--monitor under 21.2.3; 21.3--file under 21.3.1; the six file output programs (21.3--fdisplay, 21.3--fdisplay-boh, 21.3--fwrite, 21.3--fwrite-boh, 21.3--fmonitor, 21.3--fstrobe) under 21.3.2; 21.3--fgetc and 21.3--ungetc under 21.3.4.1; 21.3--fgets under 21.3.4.2; 21.3--fscanf and 21.3--sscanf under 21.3.4.3; 21.3--fread under 21.3.4.4; 21.3--fpos under 21.3.5; 21.3--fflush under 21.3.6; 21.3--ferror under 21.3.7; 21.3--feof under 21.3.8. 21.7--dumpfile models calls of 21.7.1.1 to 21.7.1.6 and 21.7--dumpports calls of 21.7.3.1 to 21.7.3.5; each is counted under its parent subclause (21.7.1 and 21.7.3), and section 5 names it next to each child subclause. The programs 21.4--readmemb, 21.4--readmemh, 21.6--test and 21.6--value stay on 21.4 and 21.6, which hold their syntax.

**Result legend.** PASS, FAIL, BUILD ERROR and CRASH are as gtest and the build report them. SKIPPED = the test called `GTEST_SKIP()`. One case is skipped, and it is an unconditional skip of a run-time check (TEST-1); no skip waits for an HLC fix. One case, in 21.2--strobe, checks the top-level module only when the model is elaborated; no run produced an elaborated model.

**Finding labels.**

- BUG-n: a log, model dump or repro shows HLC contradicting IEEE 1800-2023. A BUG marked UNVERIFIED still lacks that log.
- TEST-n: a defect in a test: a wrong expectation, a missing check, a check that locks in a bug, a header that cites the standard wrongly, or a case that can never run.
- OBS-n: worth knowing, but not an LRM violation.

**How a test works.** Each program compiles its fixture with HLC through the fixture's `.hlc` command file, then walks the definition model: the module, its variables, its initial, final or always block, the call of the system task or function, its name and its arguments, and in four programs the 6.21 error. No case evaluates a call, opens a file or checks a rule on illegal arguments, so 20 repros, each a minimal `.sv` file that HLC parses and nothing runs, show how HLC handles those rules and the subclauses no program covers (section 4).
