# Rules, classification and standing decisions

## Evidence

- Only results backed by a build log, run log, model dump or repro that you saw in this session
  count. Label anything else UNVERIFIED and say what is missing.
- If you cannot build or run, say so plainly and ask the user for the logs. Never report a
  result you did not see. Do not guess: list missing information as an input needed (section 7).
- Quote HLC messages verbatim. Only cut the `$Source01/<fixture>.sv:` path down to line:column,
  and say so when a long expected-token list is shortened.
- Quote the LRM verbatim from `lrm_clause.txt`, with the clause number.
- Name the platform the results come from (so far: Windows only).

## Findings

- **BUG-n**: a log, dump or repro shows HLC contradicting an IEEE 1800-2023 requirement. Quote
  the requirement. Only a BUG may make a test red. Each BUG needs a minimal repro or a fixture
  line, the exact HLC output, the component (parser, semantic checks, definition model,
  elaborated model, preprocessor) and whether a test covers it. A BUG without a log you saw is
  "UNVERIFIED, do not file yet".
- **TEST-n**: a defect in a test: an expectation against the standard, a case that locks in a
  BUG, a name, header or failure message that misdescribes what is checked, an unconditional
  `GTEST_SKIP()` where the check should be gated on `m_design->getElaborated()`, fixture
  options the `.hlc` file does not pass (such as `:defines:` without `+define+`), or a missing
  check. Give the fix.
- **OBS-n**: worth knowing, not a bug: message wording or spelling, platform dependency,
  follow-on messages, model internals in a message, behaviour the LRM permits either way.
- **HLDB model conventions** go in section 6 "What is NOT checked", never in the failures. The
  definition model must hold all source information; how it represents it is HLC's choice. A
  shape difference that loses no information is a convention (for example an unsized literal
  with size -1, values and ranges kept as written). A representation that loses or misplaces
  information is a BUG.
- Implicit nets are not created in the definition model by project decision: OBS, not BUG.
- **AGAINST THE STANDARD**: a case whose expectation contradicts a requirement. Always mark it
  in section 1 and list it in section 2. "AGAINST THE FIXTURE": a case that checks a failure
  path only because the command file drops the fixture's own setup (for example its defines).
- When the LRM allows but does not require a diagnostic ("may issue an error"), either outcome
  is acceptable; say which one HLC chose.
- Ambiguous LRM text: state the reading used, write "(interpretation)" where it is used, and
  list every interpretation in section 7.

## Counting

- **Rules of other clauses.** A chapter's test may assert a rule of another clause (chapter 5
  asserts 7.4.2, chapter 7 asserts 11.5.1). Give it the last row of section 1, clause cell
  "<X.Y> (outside clause N)" or "(asserted by a chapter N test)". It is not one of the clause's
  requirements: leave it out of the verdict's counts and mention it in one extra sentence. In
  section 5 its bug goes under Bug ID as "None; BUG-n is found here but breaks <X.Y>" and does
  not lower the subclause's status. The bug keeps the other clause in the bug table.
- **Other editions' numbers.** Programs and fixture tags may carry IEEE 1800-2017 subclause
  numbers (chapter 7: `7.4.3_*` tests 2023's 7.4.6, `7.4.4_*` 7.4.3, `7.4.5_*` 7.4.4). Count
  each program under its 2023 subclause through `<suite>/docs/coverage/chapters/chapter-N/clause_map.json`, explain the
  mapping in a "Clause numbers" paragraph after the scope table, and list the renames as one
  TEST finding. Map a program by content when its name and tag disagree (say so).
- **Numbers in the text.** The verdict's counts, the status counts of sections 1 and 5, the scope
  table and the repro count are generated from `run/` and report.yaml. Do not write counts in
  `verdict` or the notes: they would go stale (`covsite.py validate` warns about them).

## Scope

- Simulation-dependent behaviour (run-time values, `$display` output, `:assert:` lines) is out
  of scope. A section 1 requirement that only a simulator can show is Not tested, with "Run
  time, out of scope" under HLC reports. A case named Runtime...RequiresSimulation that passes
  on a format string only is a TEST finding (misleading name), not evidence.
- Reduction and elaboration are in scope. Elaboration-only results stay UNVERIFIED until the
  user names the HLC option that produces the elaborated model.

## Statuses

Used per requirement in section 1 and per subclause in section 5:

- **Supported**: every tested aspect passes and no bug affects it.
- **Partially supported**: a bug affects part of it.
- **Not supported**: HLC gets the requirement wrong.
- **Not tested**: no test checks it (a direct HLC run or repro may still show HLC's behaviour;
  say so in "HLC reports").
- **Not applicable**: informative text.
- **UNVERIFIED**: the evidence needs the elaborated model or a log you do not have.

## Standing decisions of the report owner (2026-12-13 and 2026-12-15)

- The coverage sheet is a reference for topic names only. It may be out of date or wrong: take
  no status, column or flag from it. Scope comes from the LRM text, results from your runs.
- The elaborated model comes from an HLC option whose name is still unknown. In HLC 1.84,
  `-d inst`, `-parse` and `-top` leave the dump unchanged, and `-elab` and `-elabuhdm` are
  ignored with `[WRN:CM5010]`. Re-check this when the HLC version changes.
- Time-literal scaling belongs only to the elaborated model; unscaled values in the definition
  model are its intended form.
- LRM interpretations are kept for now, each marked and listed.
- A fixture's `:defines:` should reach HLC as `+define+` options in its `.hlc` file.
- Report Windows results only, for now, and say so.
- Report format: at most 5 tests per requirement; section 2 is the single per-program table;
  the bug table is ready to file as GitHub issues; no table that repeats every test case.
- Every table cell stands on its own, because readers filter and copy rows: name the case or
  program; never "Same", "As above", "Same numbering" or "Net names". Write program names in
  full (not `7.9.5_...last` or `_rsort`); more than 5 programs may be a code-formatted glob
  with its count, such as "8 programs `7.11_*`".

## Facts about the suite (true for HLC 1.84; re-check when they matter)

- A test program is `hlc/Google/chapter-N/<name>/test_<target>.cpp` with `<name>.hlc`; the
  build target and executable are named after the `.cpp`, which can differ from the folder.
- Fixtures are `tests/Google/chapter-N/*.sv`, with a header of `:name:`, `:description:`,
  `:tags:`, `:type:`, `:should_fail_because:` and `:defines:` lines.
- Numbered programs pass `-timescale=1ns/1ns -d ast -d db`, many also `-nobuiltin`.
  Unnumbered programs omit `-timescale` and print `[WRN:PA5506] No timescale set`; leave that
  warning out of the rows and say so once in the section 2 intro.
- Every program prints top-module notes (EL6904, EL6905); the scripts drop them.
- With `-d db`, HLC prints the definition model into `hlc.log`; that is the "model dump".
- Tests check the definition model (not the elaborated one), so binding, not connections.

## Public content

The report is published: report.yaml, `run/` and `repro/` live in the public davtests repository
and become a public web page. HLC and HLDB are private.

- Describe what HLC does, observably: its messages, the model it builds (HLDB classes and
  accessors under `include/hldb` are public), the IEEE standard. Never how: no internal class,
  pass or function of HLC, no source, grammar or model file, no private repository or issue
  number, no local path, working-copy name, branch or task number.
- The component column uses the public names only: Parser, Preprocessor, Semantic checks,
  Definition model, Elaborated model.
- Quote the standard briefly (a sentence or two, with its clause number); never paste passages.
- Raw logs, model dumps and the LRM extracts stay in the evidence folder; only `cov.py export`
  copies results into the repository, with local paths removed.
- `covsite.py validate` fails on the patterns of `docs/coverage/tools/private_terms.txt`; it cannot
  catch everything, so read what you write with this list in mind.
- Do not change the repository's tests or fixtures as part of the report: put the fix in the TEST
  table. If the user later asks for test changes, follow the repository's `CLAUDE.md`.

## Token budget

Work in the main session, with no subagents unless the user asks. Let the scripts do the
counting, extraction and comparison. Read one program's inventory file at a time, in batches.
On a refresh, read report.yaml only around the entries you change.
