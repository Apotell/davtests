## Scope and method

Every result in this report comes from a build log, run log, model dump or repro produced on Windows 11 on 2026-12-17; nothing else is reported, and anything not backed by a log is marked UNVERIFIED. Only Windows results are reported. The requirements come from the IEEE 1800-2023 text of Clause 17; the coverage sheet was used for topic names only.

| Item | Value |
|---|---|
| Product under test | HLC 1.84 (`VERSION: 1.84` in every run log), install `D:\Apotelle\davtests\build` |
| Test suite | davtests at commit bd6dd7023 (2026-12-14), folder `hlc/Google/chapter-17`: 3 test programs, 9 test cases. origin/master is at c7a175db1 (2026-12-16) and changes no file under chapter 17, so the report stays on bd6dd7023 |
| Fixtures | `tests/Google/chapter-17`: 3 SystemVerilog files, each compiled by its test's `.hlc` command file (two of them with `-nobuiltin`). Each fixture holds illegal lines that its test expects HLC to report, and some legal lines next to them |
| Standard | IEEE 1800-2023, Clause 17 “Checkers” (pages 503-521) |
| Coverage sheet | A reference for topic names only; it may be out of date |
| Build | CMake + Ninja, clang++ (LLVM), RelWithDebInfo: 3 of 3 programs built, 0 errors |
| Run | Each program started directly from its own test folder, one at a time, HLC `bin` and `lib` on PATH; gtest XML and full console output kept |
| Evidence folder | `D:\Apotelle\davtests\out\coverage-report\chapter-17\` (run snapshot `runs/20261217-181046`, 26 repros in `repro/`) |

**Result legend.** PASS, FAIL, BUILD ERROR and CRASH are as gtest and the build report them. SKIPPED = the test called `GTEST_SKIP()`. No chapter 17 case is skipped, no program gates a check on `getElaborated()`, and no run produced an elaborated model.

**Finding labels.**

- BUG-n: a log, model dump or repro shows HLC contradicting IEEE 1800-2023. A BUG marked UNVERIFIED still lacks that log.
- TEST-n: a defect in a test: a wrong expectation, a missing check, or a check that locks in a bug.
- OBS-n: worth knowing, but not an LRM violation.

**How a test works.** Each program compiles its fixture with HLC through the fixture's `.hlc` command file, then checks the definition model that HLC produces and, for fixtures that should fail, HLC's diagnostics. The three chapter 17 programs check 9 cases between them, so most clause 17 rules have no test; 26 repros, each a minimal `.sv` file, show how HLC handles those rules (section 4).
