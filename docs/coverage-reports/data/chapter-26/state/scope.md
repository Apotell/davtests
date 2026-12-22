## Scope and method

Every result in this report comes from a build log, run log, model dump or repro produced on Windows 11 on 2026-12-18; nothing else is reported, and anything not backed by a log is marked UNVERIFIED. Only Windows results are reported. The requirements come from the IEEE 1800-2023 text of Clause 26; the coverage sheet was used for topic names only.

| Item | Value |
|---|---|
| Product under test | HLC 1.84 (`VERSION: 1.84` in every run log), install `D:\Apotelle\davtests\build` |
| Test suite | davtests at commit bd6dd7023 (2026-12-14), folder `hlc/Google/chapter-26`: 79 test programs, 231 test cases that ran, plus 10 programs that do not build |
| Newer suite commits | origin/master has newer commits that change 13 files of this chapter's tests and fixtures. They were not built (they may need a newer HLC), so the report stays on bd6dd7023 |
| Fixtures | `tests/Google/chapter-26`: 79 SystemVerilog files, each compiled by its test's `.hlc` command file with `-timescale=1ns/1ns -d ast -d db`; two (26.2--package-decl and 26.3--package-ref) also pass `-nobuiltin`. Each fixture holds one or a few packages and the modules that import or reference them |
| Standard | IEEE 1800-2023, Clause 26 "Packages" (pages 806-817) |
| Coverage sheet | A reference for topic names only; it may be out of date |
| Build | CMake + Ninja, clang++ (LLVM), RelWithDebInfo: 69 of 79 programs built, 10 errors (OBS-3) |
| Run | Each built program started directly from its own test folder, one at a time, HLC `bin` and `lib` on PATH; gtest XML and full console output kept |
| Evidence folder | `D:\Apotelle\davtests\out\coverage-report\chapter-26\` (run snapshot `runs/20261218-194237`, 26 repros in `repro/`, the build log in the snapshot) |

**Result legend.** PASS, FAIL, BUILD ERROR and CRASH are as gtest and the build report them. SKIPPED = the test called `GTEST_SKIP()`. 7 cases are skipped: 6 call `GTEST_SKIP()` unconditionally while an HLC bug is pending (TEST-1), and 1 is gated on the elaborated model with `getElaborated()`; no run produced an elaborated model. No case needs a simulator. 10 programs do not build because their sources use an accessor or an event type that HLC 1.84 lacks; their cases did not run.

**Finding labels.**

- BUG-n: a log, model dump or repro shows HLC contradicting IEEE 1800-2023. A BUG marked UNVERIFIED still lacks that log.
- TEST-n: a defect in a test: a wrong expectation, a missing check, a check that locks in a bug, or a skip that hides a bug.
- OBS-n: worth knowing, but not an LRM violation.

**How a test works.** Each program compiles its fixture with HLC through the fixture's `.hlc` command file, then walks the definition model: the packages, their items, the import and export items of a scope, and the binding of each reference to the package item or local item it names; the programs that should fail check that HLC reports an error on a line. The tests do not elaborate the design, so a rule that needs an instance (a hierarchical reference through an instance) is UNVERIFIED. 26 repros, each a minimal `.sv` file, show how HLC handles the rules that no passing test covers and the code of the programs that do not build (section 4).
