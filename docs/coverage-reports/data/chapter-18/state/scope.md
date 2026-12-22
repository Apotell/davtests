## Scope and method

Every result in this report comes from a build log, run log, model dump or repro produced on Windows 11 on 2026-12-17 and 2026-12-18; nothing else is reported, and anything not backed by a log is marked UNVERIFIED. Only Windows results are reported. The requirements come from the IEEE 1800-2023 text of Clause 18; the coverage sheet was used for topic names only.

| Item | Value |
|---|---|
| Product under test | HLC 1.84 (`VERSION: 1.84` in every run log), install `D:\Apotelle\davtests\build` |
| Test suite | davtests at commit bd6dd7023 (2026-12-14), folder `hlc/Google/chapter-18`: 146 test programs, 1718 test cases. origin/master is at c7a175db1 (2026-12-16); since bd6dd7023 it changes only the golden `.log` files of chapter 18, not a test or a fixture, so the report stays on bd6dd7023 |
| Fixtures | `tests/Google/chapter-18`: 146 SystemVerilog files, each compiled by its test's `.hlc` command file. 80 programs also compile the UVM 1800.2-2017 library (`third_party/UVM`), 56 pass `-nobuiltin`, and 144 pass `-timescale=1ns/1ns`. 11 fixtures are illegal on purpose and their tests expect HLC's errors; 144 are named after IEEE 1800-2017 or 2023 subclauses, and 2 (randc\_real and external\_constraint\_in\_package) have no number |
| Standard | IEEE 1800-2023, Clause 18 “Constrained random value generation” (pages 522-574) |
| Coverage sheet | A reference for topic names only; it may be out of date |
| Build | CMake + Ninja, clang++ (LLVM), RelWithDebInfo: 146 of 146 programs built, 0 errors |
| Run | Each program started directly from its own test folder, one at a time, HLC `bin` and `lib` on PATH; gtest XML and full console output kept |
| Evidence folder | `D:\Apotelle\davtests\out\coverage-report\chapter-18\` (run snapshot `runs/20261217-235139`, 19 repros in `repro/`, model dumps in `hlc/`) |

**Result legend.** PASS, FAIL, BUILD ERROR and CRASH are as gtest and the build report them. SKIPPED = the test called `GTEST_SKIP()`. 34 cases skip a run-time check because `getElaborated()` is false, and no run produced an elaborated model; the other 25 skips are unconditional (section 3).

**Finding labels.**

- BUG-n: a log, model dump or repro shows HLC contradicting IEEE 1800-2023. A BUG marked UNVERIFIED still lacks that log.
- TEST-n: a defect in a test: a wrong expectation, a missing check, or a check that locks in a bug.
- OBS-n: worth knowing, but not an LRM violation.

**How a test works.** Each program compiles its fixture with HLC through the fixture's `.hlc` command file, then checks the definition model that HLC produces and, for fixtures that should fail, HLC's diagnostics. Most chapter 18 fixtures come in pairs: a plain version and a UVM version that calls the same code from a `uvm_env`. The cases check declarations, constraints and calls in the model; what the solver would pick, and every other run-time value, is out of reach without a simulator. 19 repros, each a minimal `.sv` file, show how HLC handles the rules that no test checks (section 4).
