## Scope and method

Every result in this report comes from a build log, run log, model dump or repro produced on Windows 11 on 2026-12-18; nothing else is reported, and anything not backed by a log is marked UNVERIFIED. Only Windows results are reported. The requirements come from the IEEE 1800-2023 text of Clause 29; the coverage sheet was used for topic names only.

| Item | Value |
|---|---|
| Product under test | HLC 1.84 (`VERSION: 1.84` in the run log), install `D:\Apotelle\davtests\build` |
| Test suite | davtests at commit bd6dd7023 (2026-12-14), folder `hlc/Google/chapter-29`: 1 test program, 3 test cases. origin/master is at 13c9dcbec and changes 4 files of this chapter (it adds the program 29.3--udp-prim-type with its command file, log, test and fixture); they were not built, because they may need a newer HLC, so the report stays on bd6dd7023 |
| Fixtures | `tests/Google/chapter-29`: 1 SystemVerilog file, `29.3.4--illegal-udp-table.sv`, compiled by its test's `.hlc` command file with `-nobuiltin`. It holds two UDPs and no module: the combinational `p1` with three illegal rows and the legal sequential `p2` |
| Standard | IEEE 1800-2023, Clause 29 "User-defined primitives" (pages 860-870) |
| Coverage sheet | A reference for topic names only; it may be out of date |
| Build | CMake + Ninja, clang++ (LLVM), RelWithDebInfo: 1 of 1 programs built, 0 errors |
| Run | The program started directly from its own test folder, HLC `bin` and `lib` on PATH; gtest XML and full console output kept |
| Evidence folder | `D:\Apotelle\davtests\out\coverage-report\chapter-29\` (run snapshot `runs/20261218-193518`, 45 repros in `repro/`, 5 extra runs in `variants/`) |

**Result legend.** PASS, FAIL, BUILD ERROR and CRASH are as gtest and the build report them. SKIPPED = the test called `GTEST_SKIP()`. No chapter 29 case is skipped, and none is gated on an elaborated model.

**Finding labels.**

- BUG-n: a log, model dump or repro shows HLC contradicting IEEE 1800-2023. A BUG marked UNVERIFIED still lacks that log.
- TEST-n: a defect in a test: a wrong expectation, a missing check, or a check that locks in a bug.
- OBS-n: worth knowing, but not an LRM violation.

**How a test works.** The program compiles its fixture with HLC through the fixture's `.hlc` command file, then looks for the error that HLC reports for each illegal table row, by its message text, line and column. The chapter has no other test, so 45 repros, each a minimal `.sv` file, show how HLC handles the rules of UDP headers, ports, tables, initial statements and instances (section 4). The default flow builds the definition model, where HLC holds each UDP with its ports, table entries and initial statement.
