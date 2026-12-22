## Scope and method

Every result in this report comes from a build log, run log, model dump or repro produced on Windows 11 on 2026-12-18; nothing else is reported, and anything not backed by a log is marked UNVERIFIED. Only Windows results are reported. The requirements come from the IEEE 1800-2023 text of Clause 24; the coverage sheet was used for topic names only.

| Item | Value |
|---|---|
| Product under test | HLC 1.84 (`VERSION: 1.84` in every run log), install `D:\Apotelle\davtests\build` |
| Test suite | davtests at commit bd6dd7023 (2026-12-14), folder `hlc/Google/chapter-24`: 4 test programs, 12 test cases |
| Newer suite commits | origin/master has newer commits that change 14 files of the chapter 24 tests and fixtures; they were not built (they may need a newer HLC), so the report stays on bd6dd7023 |
| Fixtures | `tests/Google/chapter-24`: 4 SystemVerilog files, each compiled by its test's `.hlc` command file with `-timescale=1ns/1ns -d ast -d db` |
| Standard | IEEE 1800-2023, Clause 24 "Programs" (pages 774-779) |
| Coverage sheet | A reference for topic names only; it may be out of date |
| Build | CMake + Ninja, clang++ (LLVM), RelWithDebInfo: 4 of 4 programs built, 0 errors |
| Run | Each program started directly from its own test folder, one at a time, HLC `bin` and `lib` on PATH; gtest XML and full console output kept |
| Evidence folder | `D:\Apotelle\davtests\out\coverage-report\chapter-24\` (run snapshot `runs/20261218-183052`, 34 repros in `repro/`) |

**Result legend.** PASS, FAIL, BUILD ERROR and CRASH are as gtest and the build report them. SKIPPED = the test called `GTEST_SKIP()`. No chapter 24 case is skipped, and no program gates a check on an elaborated model; no run produced an elaborated model.

**Finding labels.**

- BUG-n: a log, model dump or repro shows HLC contradicting IEEE 1800-2023. A BUG marked UNVERIFIED still lacks that log.
- TEST-n: a defect in a test: a wrong expectation, a missing check, or a check that locks in a bug. Chapter 24 has none.
- OBS-n: worth knowing, but not an LRM violation.

**How a test works.** Each program compiles its fixture with HLC through the fixture's `.hlc` command file, then walks the definition model: the package or compilation unit, the subroutine, class or covergroup declared in an anonymous program, its parent, its start line and the call that binds to it, and the error count. The four tests cover only the anonymous programs of 24.6. Because few tests exist, 34 repros, each a minimal `.sv` file, show how HLC handles the other rules of the clause (section 4), each with a control line that HLC handles correctly where one exists.
