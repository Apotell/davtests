## Scope and method

Every result in this report comes from a build log, run log, model dump or repro produced on Windows 11 on 2026-12-18; nothing else is reported, and anything not backed by a log is marked UNVERIFIED. Only Windows results are reported. The requirements come from the IEEE 1800-2023 text of Clause 20; the coverage sheet was used for topic names only.

| Item | Value |
|---|---|
| Product under test | HLC 1.84 (`VERSION: 1.84` in every run log), install `D:\Apotelle\davtests\build` |
| Test suite | davtests at commit bd6dd7023 (2026-12-14), folder `hlc/Google/chapter-20`: 46 test programs, 391 test cases. origin/master is at c7a175db1 (2026-12-16) and changes no file under chapter 20, so the report stays on bd6dd7023 |
| Fixtures | `tests/Google/chapter-20`: 46 SystemVerilog files, each compiled by its test's `.hlc` command file with `-timescale=1ns/1ns -d ast -d db -nobuiltin`. Each fixture calls one system task or function, or a few of the same kind, in an initial block; ten of them also hold a 6.21 error that their tests expect (OBS-1) |
| Standard | IEEE 1800-2023, Clause 20 “Utility system tasks and system functions” (pages 619-653) |
| Coverage sheet | A reference for topic names only; it may be out of date |
| Build | CMake + Ninja, clang++ (LLVM), RelWithDebInfo: 46 of 46 programs built, 0 errors |
| Run | Each program started directly from its own test folder, one at a time, HLC `bin` and `lib` on PATH; gtest XML and full console output kept |
| Evidence folder | `D:\Apotelle\davtests\out\coverage-report\chapter-20\` (run snapshot `runs/20261218-091157`, 21 repros in `repro/`, 7 extra runs in `variants/`, the clause map in `clause_map.json`) |

**Result legend.** PASS, FAIL, BUILD ERROR and CRASH are as gtest and the build report them. SKIPPED = the test called `GTEST_SKIP()`. No chapter 20 case is skipped. One case, in 20.4--printtimescale-hier, checks the top-level modules only when the model is elaborated; no run produced an elaborated model.

**Finding labels.**

- BUG-n: a log, model dump or repro shows HLC contradicting IEEE 1800-2023. A BUG marked UNVERIFIED still lacks that log.
- TEST-n: a defect in a test: a wrong expectation, a missing check, a check that locks in a bug, or a header that cites the standard wrongly.
- OBS-n: worth knowing, but not an LRM violation.

**How a test works.** Each program compiles its fixture with HLC through the fixture's `.hlc` command file, then walks the definition model: the module, its initial block, the call of the system task or function, its name and its arguments, and in some programs the error count or the 6.21 error. No case evaluates a call or checks a rule on illegal arguments, so 21 repros, each a minimal `.sv` file, show how HLC handles those rules and the subclauses no program covers (section 4).
