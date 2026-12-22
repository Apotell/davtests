## Scope and method

Every result in this report comes from a build log, run log, model dump or repro produced on Windows 11 on 2026-12-18; nothing else is reported, and anything not backed by a log is marked UNVERIFIED. Only Windows results are reported. The requirements come from the IEEE 1800-2023 text of Clause 27; the coverage sheet was used for topic names only. Generate constructs are expanded only by elaboration, so the report separates what the definition model shows (generate scopes, genvars, names and bindings, the items in a block) from the expanded instances, which are UNVERIFIED.

| Item | Value |
|---|---|
| Product under test | HLC 1.84 (`VERSION: 1.84` in every run log), install `D:\Apotelle\davtests\build` |
| Test suite | davtests at commit bd6dd7023 (2026-12-14), folder `hlc/Google/chapter-27`: 65 test programs, 270 test cases |
| Newer commits not built | origin/master has newer commits (13c9dcbec, 2026-12-18) that change 59 files of this chapter's tests and fixtures. They were not built, because they may need a newer HLC; the report stays on bd6dd7023 and HLC 1.84 |
| Fixtures | `tests/Google/chapter-27`: 65 SystemVerilog files, each compiled by its test's `.hlc` command file with `-timescale=1ns/1ns -d ast -d db -nobuiltin`. Each fixture holds one generate construct or a few of one kind: a module, an interface, a checker or a program |
| Standard | IEEE 1800-2023, Clause 27 “Generate constructs” (pages 818-828) |
| Coverage sheet | A reference for topic names only; it may be out of date |
| Build | CMake + Ninja, clang++ (LLVM), RelWithDebInfo: 64 of 65 programs built, 1 program with 10 compiler errors (27.2--gen\_in\_program) |
| Run | Each program started directly from its own test folder, one at a time, HLC `bin` and `lib` on PATH; gtest XML and full console output kept |
| Evidence folder | `D:\Apotelle\davtests\out\coverage-report\chapter-27\` (run snapshot `runs/20261218-194208`, 23 repros in `repro/`, 12 one-line runs in `variants/`, the clause map in `clause_map.json`) |

**Clause numbers.** Three programs are tagged 27.2 and assert footnote 35 of Syntax 27-1, which is part of 27.3 "Generate construct syntax". This report counts 27.2--gen\_in\_checker, 27.2--gen\_in\_interface and 27.2--gen\_interface\_modport\_err under 27.3 (TEST-2). 27.2--gen\_in\_program stays under 27.2: it asserts an Annex A.1.7 rule that the clause 27 overview applies to programs.

**Result legend.** PASS, FAIL, BUILD ERROR and CRASH are as gtest and the build report them. SKIPPED = the test called `GTEST_SKIP()`. 33 cases are skipped: 23 wait for an HLC fix (each shown by a repro, section 3), 8 are gated on `getElaborated()` because the check needs the elaborated model, and 2 expect an error where HLC warns (TEST-3). No case needs a simulator. 8 programs gate such a check on `getElaborated()` or skip when no elaborated model exists, and no run produced an elaborated model.

**Finding labels.**

- BUG-n: a log, model dump or repro shows HLC contradicting IEEE 1800-2023. A BUG marked UNVERIFIED still lacks that log.
- TEST-n: a defect in a test: a wrong expectation, a missing check, a check that locks in a bug, or a name that cites the standard wrongly.
- OBS-n: worth knowing, but not an LRM violation.

**How a test works.** Each program compiles its fixture with HLC through the fixture's `.hlc` command file, then walks the definition model (the module, its generate statements and blocks, genvars, names and bindings) and, for a fixture that should fail, HLC's diagnostics. A test that needs an expanded generate block is gated on an elaborated model. The 23 repros, each a minimal `.sv` file, show how HLC handles the illegal-code rules that the tests skip and the rules no program covers (section 4).
