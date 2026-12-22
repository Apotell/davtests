## Scope and method

Every result in this report comes from a build log, run log, model dump or repro produced on Windows 11 on 2026-12-18; nothing else is reported, and anything not backed by a log is marked UNVERIFIED. Only Windows results are reported. The requirements come from the IEEE 1800-2023 text of Clause 25; the coverage sheet was used for topic names only.

| Item | Value |
|---|---|
| Product under test | HLC 1.84 (`VERSION: 1.84` in every run log), install `D:\Apotelle\davtests\build` |
| Test suite | davtests at commit bd6dd7023 (2026-12-14), folder `hlc/Google/chapter-25`: 176 test programs, 725 test cases |
| Newer suite commits | origin/master has newer commits that change 49 files of this chapter's tests and fixtures; they were not built (they may need a newer HLC), and the report stays on bd6dd7023 |
| Fixtures | `tests/Google/chapter-25`: 176 SystemVerilog files, each compiled by its test's `.hlc` command file; 175 programs pass `-timescale=1ns/1ns -d ast -d db` and 113 of the 176 also pass `-nobuiltin` |
| Standard | IEEE 1800-2023, Clause 25 "Interfaces" (pages 780-806) |
| Coverage sheet | A reference for topic names only; it may be out of date |
| Build | CMake + Ninja, clang++ (LLVM), RelWithDebInfo: 176 of 176 programs built, 0 errors |
| Run | Each program started directly from its own test folder, one at a time, HLC `bin` and `lib` on PATH; gtest XML and full console output kept |
| Evidence folder | `D:\Apotelle\davtests\out\coverage-report\chapter-25\` (run snapshot `runs/20261218-183134`, 29 repros in `repro/`) |

**Result legend.** PASS, FAIL, BUILD ERROR and CRASH are as gtest and the build report them. SKIPPED = the test called `GTEST_SKIP()`. All 55 skips are unconditional and none needs a simulator: 35 wait for an HLC fix, 19 are checks that need the elaborated model (TEST-1) and 1 compares a message identifier (OBS-7). Two programs (25.7.1--if\_task\_generic\_port and 25.7.3--if\_modport\_import\_exported\_task) mention `getElaborated()`; no run produced an elaborated model.

**Finding labels.**

- BUG-n: a log, model dump or repro shows HLC contradicting IEEE 1800-2023. A BUG marked UNVERIFIED still lacks that log.
- TEST-n: a defect in a test: a wrong expectation, a missing check, a skip that should be gated, or a header that no longer matches the cases.
- OBS-n: worth knowing, but not an LRM violation.

**How a test works.** Each program compiles its fixture with HLC through the fixture's `.hlc` command file, then walks the definition model (module definitions, interface ports, modports, instances and their binding, not the elaborated connections) and, for fixtures that should fail, HLC's diagnostics. The 29 repros, each a minimal `.sv` file with a control line where one exists, show how HLC handles the rules that no program asserts and the cases that the suite skips (section 4).
