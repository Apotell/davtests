## Scope and method

Every result in this report comes from a build log, run log, model dump or repro produced on Windows 11 on 2026-12-18; nothing else is reported, and anything not backed by a log is marked UNVERIFIED. Only Windows results are reported. The requirements come from the IEEE 1800-2023 text of Clause 23; the coverage sheet was used for topic names only.

| Item | Value |
|---|---|
| Product under test | HLC 1.84 (`VERSION: 1.84` in every run log), install `D:\Apotelle\davtests\build` |
| Test suite | davtests at commit bd6dd7023 (2026-12-14), folder `hlc/Google/chapter-23`: 119 test programs, 665 test cases |
| Newer suite commits | origin/master has newer commits that change 49 files of this chapter's tests and fixtures. They were not built (they may need a newer HLC), so this report stays on bd6dd7023 |
| Fixtures | `tests/Google/chapter-23`: 119 SystemVerilog files, each compiled by its test's `.hlc` command file. 82 programs pass `-timescale=1ns/1ns -d ast -d db` (4 of them also `-nobuiltin`); 37 pass only `-wd` and the fixture |
| Standard | IEEE 1800-2023, Clause 23 "Modules and hierarchy" (pages 728-773) |
| Coverage sheet | A reference for topic names only; it may be out of date |
| Build | CMake + Ninja, clang++ (LLVM), RelWithDebInfo: 119 of 119 programs built, 0 errors |
| Run | Each program started directly from its own test folder, one at a time, HLC `bin` and `lib` on PATH; gtest XML and full console output kept |
| Evidence folder | `D:\Apotelle\davtests\out\coverage-report\chapter-23\` (run snapshot `runs/20261218-183440`, 33 repros in `repro/`) |

**Result legend.** PASS, FAIL, BUILD ERROR and CRASH are as gtest and the build report them. SKIPPED = the test called `GTEST_SKIP()`. 14 of the 55 skipped cases call it unconditionally because HLC breaks the rule they check (section 3, TEST-1); 41 are gated on `m_design->getElaborated()` and need the elaborated model, which no run produced, so what they check is UNVERIFIED. No case needs a simulator. The 41 gated cases sit in 18 programs.

**Finding labels.**

- BUG-n: a log, model dump or repro shows HLC contradicting IEEE 1800-2023. A BUG marked UNVERIFIED still lacks that log.
- TEST-n: a defect in a test: a wrong expectation, a missing check, an unconditional skip, or a check that locks in a bug.
- OBS-n: worth knowing, but not an LRM violation.

**How a test works.** Each program compiles its fixture with HLC through the fixture's `.hlc` command file, then walks the definition model that HLC builds (modules, ports, port expressions, declarations, instantiations and their connections, parameters) and, for fixtures that should fail, checks HLC's diagnostics on the illegal line. The programs of this chapter test the definition model, so a rule that needs an instance tree (top-level instances, instance arrays, parameter values per instance) is UNVERIFIED. 33 repros, each a minimal `.sv` file, show how HLC handles the rules that no program checks and the rules whose program is skipped (section 4).
