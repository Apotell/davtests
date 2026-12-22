## Scope and method

Every result in this report comes from a build log, run log, model dump or repro produced on Windows 11 on 2026-12-18; nothing else is reported, and anything not backed by a log is marked UNVERIFIED. Only Windows results are reported. The requirements come from the IEEE 1800-2023 text of Clause 22; the coverage sheet has a chapter 22 heading but no rows, and was used for topic names only.

| Item | Value |
|---|---|
| Product under test | HLC 1.84 (`VERSION: 1.84` in every run log), install `D:\Apotelle\davtests\build` |
| Test suite | davtests at commit bd6dd7023 (2026-12-14), folder `hlc/Google/chapter-22`: 82 test programs, 732 test cases. origin/master is at 13c9dcbec (2026-12-18) and changes 115 files of this chapter's tests and fixtures; they were not built (they may need a newer HLC), so the report stays on bd6dd7023 |
| Fixtures | `tests/Google/chapter-22`: 82 SystemVerilog files and 1 include file (`22.4--recursive-include.svh`), each compiled by its test's `.hlc` command file. The numbered programs pass `-timescale=1ns/1ns -d ast -d db -nobuiltin`; 5 unnumbered programs pass neither `-timescale` nor `-d db` (TEST-4) |
| Standard | IEEE 1800-2023, Clause 22 "Compiler directives" (pages 704-727) |
| Coverage sheet | A reference for topic names only; its chapter 22 heading has no rows |
| Build | CMake + Ninja, build tree `out/master-build`: 82 of 82 programs built, 0 errors |
| Run | Each program started directly from its own test folder, one at a time, HLC `bin` and `lib` on PATH; gtest XML and full console output kept |
| Evidence folder | `D:\Apotelle\davtests\out\coverage-report\chapter-22\` (run snapshot `runs/20261218-183338`, 50 repros in `repro/`, model dumps of the programs in `hlc/`) |

**Result legend.** PASS, FAIL, BUILD ERROR and CRASH are as gtest and the build report them. SKIPPED = the test called `GTEST_SKIP()`. All 21 skipped cases are unconditional; none needs a simulator. 19 wait for an HLC fix (BUG-2, BUG-3, BUG-4) and 2 are stale (TEST-1). 37 programs gate 41 cases on `m_design->getElaborated()`; no run produced an elaborated model, so those cases passed on their non-elaborated branch (section 6).

**Finding labels.**

- BUG-n: a log, model dump or repro shows HLC contradicting IEEE 1800-2023. A BUG marked UNVERIFIED still lacks that log.
- TEST-n: a defect in a test: a wrong expectation, a missing check, a check that locks in a bug, or a stale skip.
- OBS-n: worth knowing, but not an LRM violation.

**How a test works.** Each program compiles its fixture with HLC through the fixture's `.hlc` command file, then checks what the preprocessor leaves in the definition model (the source file's includes, macro definitions, macro usages and directives, and the module, its net type, unconnected drive and cell flag) and, for fixtures that should fail, HLC's diagnostics. A directive changes the rest of the compilation unit, so the 50 repros, each a minimal `.sv` file, put every error case in its own file with a control line, and show how HLC handles the rules and the subclauses no program covers (section 4).
