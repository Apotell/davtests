## Scope and method

Every result in this report comes from a build log, run log, model dump or repro produced on Windows 11 on 2026-12-18; nothing else is reported, and anything not backed by a log is marked UNVERIFIED. Only Windows results are reported. The requirements come from the IEEE 1800-2023 text of Clause 28; the coverage sheet was used for topic names only.

| Item | Value |
|---|---|
| Product under test | HLC 1.84 (`VERSION: 1.84` in every run log), install `D:\Apotelle\davtests\build` |
| Test suite | davtests at commit bd6dd7023 (2026-12-14), folder `hlc/Google/chapter-28`: 2 test programs, 13 test cases |
| Newer suite not built | origin/master has newer commits that change 6 files of the chapter 28 tests and fixtures; they were not built (they may need a newer HLC), so the report stays on bd6dd7023 |
| Fixtures | `tests/Google/chapter-28`: 2 SystemVerilog files, each compiled by its test's `.hlc` command file with `-timescale=1ns/1ns -d ast -d db`. Both hold arrays of module instances on `interconnect` nets: one legal file and one with four width errors; neither holds a gate or a switch |
| Standard | IEEE 1800-2023, Clause 28 "Gate-level and switch-level modeling" (pages 829-859) |
| Coverage sheet | A reference for topic names only; it may be out of date |
| Build | CMake + Ninja, clang++ (LLVM), RelWithDebInfo: 2 of 2 programs built, 0 errors |
| Run | Each program started directly from its own test folder, one at a time, HLC `bin` and `lib` on PATH; gtest XML and full console output kept |
| Evidence folder | `D:\Apotelle\davtests\out\coverage-report\chapter-28\` (run snapshot `runs/20261218-193521`, 45 repros in `repro/`, the clause map in `clause_map.json`) |

**Clause numbers.** The two programs are named `28.3--...` and tagged 28.3, but their headers cite 28.3.6 and their cases test the instance-array rule of 28.3.6. This report counts them under 28.3.6 (OBS-1).

**Result legend.** PASS, FAIL, BUILD ERROR and CRASH are as gtest and the build report them. SKIPPED = the test called `GTEST_SKIP()`. No chapter 28 case is skipped. One case, ResolvedNetTypeIsWire in the 28.3--ic\_instance\_array program, runs its checks only when the model is elaborated; no run produced an elaborated model.

**Finding labels.**

- BUG-n: a log, model dump or repro shows HLC contradicting IEEE 1800-2023. A BUG marked UNVERIFIED still lacks that log.
- TEST-n: a defect in a test: a wrong expectation, a missing check, or a check that locks in a bug.
- OBS-n: worth knowing, but not an LRM violation.

**How a test works.** Each program compiles its fixture with HLC through the fixture's `.hlc` command file, then checks the definition model that HLC produces (the nets, the arrays of instances with their module and range, and the connections) and, for the fixture that should fail, HLC's diagnostics. No case declares a gate, a switch, a strength or a delay, so 45 repros, each a minimal `.sv` file with controls, show how HLC handles the rules of clause 28 that the programs leave out (section 4).
