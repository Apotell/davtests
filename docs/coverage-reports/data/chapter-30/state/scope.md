## Scope and method

Every result in this report comes from a repro run with HLC on Windows 11 on 2026-12-18, or from a model dump of such a run; nothing else is reported, and anything not backed by a log is marked UNVERIFIED. Only Windows results are reported. The requirements come from the IEEE 1800-2023 text of Clause 30; the coverage sheet was used for topic names only. The suite has no chapter 30 test program, so the 45 repros carry the whole report.

| Item | Value |
|---|---|
| Product under test | HLC 1.84 (`VERSION: 1.84` in every run log), install `D:\Apotelle\davtests\build` |
| Test suite | davtests at commit bd6dd7023 (2026-12-14), folder `hlc/Google/chapter-30`: it does not exist, so 0 test programs and 0 test cases |
| Newer suite | origin/master has newer commits that add the first chapter 30 test files (one program, one fixture, its command file and its log: 4 files); they were not built, and they may need a newer HLC. The report stays on bd6dd7023 with HLC 1.84 |
| Fixtures | `tests/Google/chapter-30` does not exist at the suite commit: 0 SystemVerilog fixtures |
| Standard | IEEE 1800-2023, Clause 30 "Specify blocks" (pages 870-894) |
| Coverage sheet | A reference for topic names only; it may be out of date |
| Build | CMake + Ninja: nothing to build, 0 of 0 programs built, 0 errors |
| Run | No test program to run. The repros were run one at a time with `hlc.exe` from the HLC install, HLC `bin` and `lib` on PATH |
| Evidence folder | `D:\Apotelle\davtests\out\coverage-report\chapter-30\` (run snapshot `runs/20261218-193527` with 0 programs, 45 repros in `repro/`) |

**Result legend.** PASS, FAIL, BUILD ERROR and CRASH are as gtest and the build report them; none occurs, because no program exists. SKIPPED = the test called `GTEST_SKIP()`; none exists. No run produced an elaborated model, and no requirement here depends on one.

**Finding labels.**

- BUG-n: a log, model dump or repro shows HLC contradicting IEEE 1800-2023. A BUG marked UNVERIFIED still lacks that log.
- TEST-n: a defect in a test: a wrong expectation, a missing check, a check that locks in a bug, or a missing program.
- OBS-n: worth knowing, but not an LRM violation.

**How a repro works.** Each repro is one `.sv` file with a control line that HLC handles correctly and the line that shows the finding. HLC compiles it through its `.hlc` command file (`-wd . -timescale=1ns/1ns -d db`), and the report quotes HLC's messages and, for the definition model, the dump in `hlc.log`. Where HLC reports a syntax error for a legal line, the lines before it still count as controls, and every syntax-error case has its own repro when a later line could hide behind it.
