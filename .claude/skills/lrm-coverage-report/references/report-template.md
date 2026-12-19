# Report template

Write for customers and engineers: plain sentences, exact numbers, verbatim quotes. Replace
`<...>`. Keep the section numbers and titles. Table cells cannot hold line breaks or lists:
separate items inside a cell with " • ". Example rows below come from the chapter 5 and 6
reports.

---

# Chapter <N>: <clause title> - Coverage and Defect Report

No byline: no date chip and no author mention under the title (report owner, 2026-12-16).

**Verdict (Windows only).** HLC <version> against the chapter <N> suite at `<commit>`: <all P
programs build | B fail to build>. Of <C> cases, **<p> PASS, <f> FAIL, <s> SKIPPED, <b> BUILD
ERROR, <x> CRASH**. <Name what the failures and skips are: HLC bug or test defect.> The pass
rate overstates conformance when it does: **<k> HLC bugs** (section 4), <j> of them locked in
by passing tests. Of the <R> requirements of clause <N> (section 1), <a> are supported, <b>
partially supported, <c> not supported, <d> not tested and <e> UNVERIFIED; <i> are informative.
<If section 1 ends with rules of other clauses: "One more row covers the <X.Y> rule that a
chapter <N> test asserts: <status> (BUG-n).">  By subclause (section 5), <s> of the <S> are
Supported for every aspect tested, <p> are Partially supported (<list>), <list> Not supported,
<list> Not tested, and <i> are introductions or informative.

All counts come from `cov.py lint` (section 1 rows of other clauses apart).

## Scope and method

One paragraph: every result comes from a build or run log produced on <OS> on <date>; nothing
else is reported, and anything not backed by a log is UNVERIFIED. Scope comes from the LRM text;
the coverage sheet was used for topic names only.

| Item | Value |
|---|---|
| Product under test | HLC <version> (`hlc --version`), install `<hlc_dir>` |
| Test suite | davtests at commit <commit> (<date>), folder `hlc/Google/chapter-<N>`: <P> test programs, <C> test cases |
| Fixtures | `tests/Google/chapter-<N>`: <F> SystemVerilog files, each compiled by its test's `.hlc` command file |
| Standard | IEEE 1800-2023, Clause <N> "<title>" (pages <a>-<b>) |
| Coverage sheet | A reference for topic names only; it may be out of date |
| Build | CMake + Ninja, <compiler>, <config>: <P> of <P> programs built, <e> errors |
| Run | Each program started directly from its own test folder, one at a time, HLC `bin` and `lib` on PATH; gtest XML and full console output kept |
| Evidence folder | `<evidence>/chapter-<N>/` (run snapshot `runs/<stamp>`, <r> repros in `repro/`) |

**Clause numbers.** (Only when `clause_map.json` moves programs.) "The chapter <N> fixtures and
test names use IEEE 1800-2017 numbers for <subclauses>. This report uses IEEE 1800-2023 numbers
throughout: the <n> `<glob>` programs test <X.Y> "<title>", ... (TEST-k)."

**Result legend.** PASS, FAIL, BUILD ERROR and CRASH are as gtest and the build report them.
SKIPPED = the test called `GTEST_SKIP()`. <Say how many skips need a simulator and how many
are HLC bugs; say how many programs gate elaboration-only checks on `getElaborated()` and that
no run produced an elaborated model.>

**Finding labels.**

- BUG-n: a log, model dump or repro shows HLC contradicting IEEE 1800-2023. A BUG marked
  UNVERIFIED still lacks that log.
- TEST-n: a defect in a test: a wrong expectation, a missing check, or a check that locks in a
  bug.
- OBS-n: worth knowing, but not an LRM violation.

**How a test works.** Each program compiles its fixture with HLC through the fixture's `.hlc`
command file, then checks the definition model that HLC produces and, for fixtures that should
fail, HLC's diagnostics.

## 1. LRM requirements: asserted or not

Intro: "One row per requirement of clause <N>, taken from the IEEE 1800-2023 text (pages
<a>-<b>); the coverage sheet was used only for topic names. **Asserted by** lists at most 5
test programs; **AGAINST THE STANDARD** marks a program whose cases expect the opposite of the
requirement. **HLC reports** is what the run log, the model dump or a repro shows. Status:
Supported, Partially supported, Not supported, Not tested, Not applicable. Run-time behaviour
(values, run-time warnings) is out of scope and marked Not tested. A requirement that needs
elaboration is UNVERIFIED, because the elaborating option is unknown (section 7)." Add, when
it applies: "The last row is a <X.Y> rule that a chapter <N> test asserts; it is not counted
among the <R> requirements of clause <N>."

| Clause | Requirement | Asserted by | HLC reports | Status |
|---|---|---|---|---|
| 5.6 | The first character is not a digit or `$` | 5.6--wrong-identifiers | `[SNT:PA5508] 17:6` for `$dollar` and `18:6` for `0number` | Supported |
| 5.7.1 | Digits must be legal for the base: `4af` is illegal | 5.7.1--integers-unsized-illegal: AGAINST THE STANDARD (2 cases expect a time constant, TEST-3) | No diagnostic; `4af` becomes a time constant of value 4 (BUG-1) | Not supported |
| 5.4 | Block comments shall not nest | none | - | Not tested |

Rows: one per testable requirement, in clause order; group sentences that state one rule.
"none" when no program asserts it; "No dedicated program; ..." when it is only asserted
incidentally. Add a final row for any rule outside the clause that a chapter test asserts
(rules.md, "Counting"). Write every program name in full.

## 2. Test inventory

Intro: "One row per test program, in clause order: <P> programs, <C> cases. **Asserts, in line
with the LRM** is what the program's cases check and the standard supports. **Asserts against
or differently from the LRM** is a case whose expectation contradicts the standard or does not
match its own name. **HLC messages in the run log** quotes every error and warning HLC printed
in the <date> run, with the `$Source01/<fixture>.sv` path cut to line:column; "none" means 0
errors and 0 warnings. **Known issues** points to section 4: BUG = HLC defect, TEST = test
defect, OBS = observation. Cases are passed/total. <Say which warnings and notes are left out,
for example PA5506 in the unnumbered programs.>"

Start from `skeleton.md` of the run snapshot: it already holds the first and fourth columns.
Each cell must read on its own: when ten programs share a defect, repeat its short form in each
row ("Case names call the queue q a net (ModuleHasOneNet, NetQExists)"), never "Same".

| Program · cases | Asserts, in line with the LRM | Asserts against or differently from the LRM | HLC messages in the run log | Known issues |
|---|---|---|---|---|
| 5.12-attributes-operator · 12/12 | `b + (* mode = "cla" *) c`: the add operation's shape | RightOperandHasModeAttribute, ModeAttributeIsStringValued and ModeAttributeValueIsCla read the attribute from the operand `c`, not from the operation | none | • BUG-6 • TEST-6 |
| 6.19--enum_anon · 10/11, 1 failed | Enum constants, variable binding | EnumBaseTypespecDefaultsToInt requires an `int` base type in the definition model (fails) | none | • TEST-21 • OBS-16 |

## 3. Build and run

A sentence with the totals and exit codes, then the per-clause table from `results.md`
(Clause | Programs | Cases | PASS | FAIL | SKIPPED; keep BUILD ERROR / CRASH only when not all
0, else add "BUILD ERROR and CRASH are 0 in every row."). Then a paragraph: how many passing
cases lock in which bugs; "Section 2 names them per program, with HLC's messages."

### Failed tests

Program | Test | Message (verbatim), then one sentence per failure saying whether it is an
HLC bug or a test defect, with its ID. "None." when no case failed.

### Skipped tests

**Caused by HLC bugs** (<k>): Program | Test | Skip message (verbatim) | What the log shows.

**Needing a simulator** (<m>): one sentence on the common skip message, then Program | Test,
every program named in full (rows may group programs that share a test name).

Any other skip (an unconditional skip of an elaboration-only check, a test defect) gets its
own table like the first, with its TEST or BUG ID under "What the log shows".

## 4. Failure analysis

Intro: how many bugs, how many locked in by passing tests, how many UNVERIFIED. "Bugs are
numbered by the clause of the rule each one breaks. TEST-n and OBS-n follow the program order
of section 2."

### Bugs in HLC (ready to file as issues)

"Each repro is a minimal `.sv` file under `repro/<id>/` in the evidence folder, with its
`.hlc` file (`-wd . -timescale=1ns/1ns -d db <id>.sv`) and `out/hlc.log`, run as
`hlc.exe -wd <dir> -o <dir>/out -f <id>.hlc -nostdout`; line numbers below refer to the `.sv`
file. Where a line is marked as the control, HLC handles it correctly, which shows the check
exists and only the stated case is missed. Every bug was seen in HLC's default flow; whether
the still-unnamed elaborating option changes any of them is UNVERIFIED." When a bug's repro
is a program's own fixture, say so and give that program's `.hlc` options instead.

| ID | Issue title | Clause | Repro | Expected (standard) | Actual (HLC log and model dump) | Component | Covered by a test? |
|---|---|---|---|---|---|---|---|
| BUG-1 | Procedural assignment to a bit-select or part-select of a net is accepted | 6.5 | r09: `wire [31:0] a;` then `always @(posedge clk) a[3:0] = 4'h1;` (line 4). Control: `a = 23;` (line 3) | "A net cannot be procedurally assigned." | Line 3 only: `[ERR:DL2507] 3:25 Illegal lhs of type wire "a".` Nothing for line 4 | Semantic checks | No. New should-fail test needed |

Issue title = the wrong behaviour in one line. Expected = the LRM quote, plus
"Interpretation: ..." when needed. Actual = exact messages, or the dump excerpt with its line
numbers. An UNVERIFIED bug is titled "UNVERIFIED, do not file yet: ...".

Then "### Evidence for each bug": one sentence naming the bugs the table shows in full (for
example "BUG-1 to BUG-4 are shown in full in the table above: each repro's log has no message
for the illegal line"), then a level-4 heading "BUG-n: <short title>" for each bug that needs
more, with a short bullet list (Test, Evidence, LRM, Root cause, Component, Coverage) and the
dump excerpt as a code block.

### Fixed since the last report (refresh only)

| ID | Issue | Fixed in | Evidence |

### Test defects

| ID | Program / case | Defect | Fix |
|---|---|---|---|

### Observations

| ID | Program | Observation |
|---|---|---|

## 5. Chapter summary table

A sentence with the per-subclause status counts, then the status rules (Supported means ...).

| Clause | Feature | Test(s) | Result | Bug ID | Customer-facing status |
|---|---|---|---|---|---|

One row per subclause; at most 5 programs in Test(s), else "<n> programs `<prefix>*`". A bug
of another clause found by a test of this subclause: Bug ID "None; BUG-n is found here but
breaks <X.Y>", status unchanged, and say so in the intro.

## 6. What is NOT checked

"The behaviours below are HLDB model conventions or out of scope, so no test and no finding
treats them as failures."

| Behavior | Where seen | Why it is not a failure |
|---|---|---|

## 7. Decisions and open items

The standing decisions that affect this chapter (Topic | Decision | Effect on this report), then
**Inputs needed** (what you need from the user, one bullet each) and **Interpretations kept
for now** (every reading marked "(interpretation)" in the report, with where it is used).
