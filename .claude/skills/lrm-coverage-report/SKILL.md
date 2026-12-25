---
name: lrm-coverage-report
description: Build or refresh the chapter-by-chapter IEEE 1800-2023 (SystemVerilog LRM) coverage and defect report for HLC and HLDB, from real build and run logs of the davtests suite, as docs/coverage/chapters/chapter-N/report.yaml in the davtests checkout (published on GitHub Pages). Use when the user asks for a "coverage report", "defect report", "LRM coverage", "conformance report" or "chapter N report", says "do chapter N", asks to refresh, update or re-run the report for a chapter after HLC or the tests changed, or asks to migrate an old (Claude Doc or PDF) chapter report into the repository.
---

# LRM coverage and defect report

The report tells customers which IEEE 1800-2023 requirements of one LRM clause ("chapter") HLC and
its HLDB model meet. It answers: which requirements an existing test asserts and which none does;
for each asserted one, which test asserts it and what HLC reports; and which HLC bugs exist, as a
table that can be filed as issues. Every statement must come from a log, model dump or repro that
you ran or read in this session.

The report is `docs/coverage/chapters/chapter-N/report.yaml` in the davtests checkout, with the run
it was judged against in `run/` and its repros in `repro/`. `docs/coverage/tools/covsite.py` turns
them into the published page and computes every count; you write only the judgment. davtests is a
public repository: see "Public content" in `references/rules.md`.

You never publish. The user reviews the change as a PR and publishes the site themselves
(`docs/coverage/README.md`).

## Settings

The plugin options give the paths (set them with `/plugin` or `claude plugin configure`):

| Option | Value |
|---|---|
| davtests checkout to report on | `${user_config.suite_dir}` |
| its configured CMake/Ninja build tree | `${user_config.build_dir}` |
| HLC install (bin, lib) | `${user_config.hlc_dir}` |
| IEEE 1800-2023 PDF | `${user_config.lrm_pdf}` |
| evidence folder (outside the repo) | `${user_config.evidence_dir}` |
| ninja executable | `${user_config.ninja}` |
| pdftotext executable | `${user_config.pdftotext}` |

If a value is empty or still reads `${user_config...`, ask the user for it and tell them how to
save it: `/plugin`, or `claude plugin configure <plugin id> --values-stdin` with a JSON object.

Below, `COV` means `python "${CLAUDE_SKILL_DIR}/scripts/cov.py" -e "<evidence folder>"` and `SITE`
means `python "<suite>/docs/coverage/tools/covsite.py"`. Run
`COV init --suite ... --build ... --hlc ... --lrm-pdf ... --ninja ... --pdftotext ...` once, and
again whenever a path changes; it checks the paths and stores them in `settings.json`.
`COV <command> -h` documents every command. Raw logs, model dumps and the LRM extracts stay in the
evidence folder; only `COV export` writes into the repository.

## Before you start

1. Read `references/rules.md` (rules, classification, standing decisions) and
   `references/report-yaml.md` (every field of report.yaml, and what is generated).
2. Get the chapter number from the user. Mode: **refresh** if
   `<suite>/docs/coverage/chapters/chapter-N/report.yaml` exists or the user says refresh/update;
   **migrate** if the user asks to bring an old Claude Doc or PDF report into the repository; else
   **new**.
3. Do all the work in this session. Do not start subagents, forks or workflows unless the user
   asks for them: they multiply token use. Read script outputs and the per-program inventory
   files, not raw logs or whole test sources.

## New report

1. **Build and run.** `COV full -c N`. It lists the programs (and warns about `:defines:` that
   the `.hlc` file does not pass), builds the test targets with ninja, runs each test program
   directly from its own folder with the HLC `bin`/`lib` on PATH (never through ctest), and
   writes a run snapshot in `chapter-N/runs/<stamp>/`: `results.md` (section 3 table and every
   non-passing case), `skeleton.md` (section 2 with counts and verbatim HLC messages filled in),
   `cases.json`, `diag.json`, `run_info.json` (date, OS, suite commit, HLC version).
   If the build tree is not configured, stop and ask the user; do not configure it yourself.
2. **LRM scope.** `COV lrm -c N` writes `lrm_outline.txt` (subclauses),
   `lrm_requirements.txt` (sentences with shall, may, can, illegal, error...) and
   `lrm_clause.txt` (the clause text, for exact quotes). Turn the sentences into `requirements`
   entries: one per testable requirement; informative subclauses are Not applicable. List every
   subclause in `subclauses`. The coverage sheet, if the user has one, is a source of topic names
   only.
   Compare the subclause titles in `lrm_outline.txt` with the program names: when programs or
   fixture tags use another edition's numbers (chapter 7 names 7.4.6 tests `7.4.3_*`), write
   `<suite>/docs/coverage/chapters/chapter-N/clause_map.json` (`{"7.4.3_arrays_*": "7.4.6"}`, exact names or globs), then run
   `COV programs -c N` and `COV collect -c N --run <stamp>` again so each program counts under
   its 2023 subclause (see rules.md, "Counting"), and explain it in `clause_numbers`. The map
   is committed with the report and kept: change it only when the suite's numbering changes.
3. **Tests.** `COV inventory -c N` writes `inventory/<program>.txt`: fixture source with line
   numbers, the `.hlc` options, the test header and each case's assertions. Read them in
   batches of about ten programs, with each program's messages from `skeleton.md`, and write
   each program's `programs` entry (`asserts`, `against`, `findings`). Note every candidate
   finding.
4. **Verify each candidate HLC bug with a minimal repro.** `COV repro -c N new rNN_short_name`,
   write the smallest `.sv` that shows it (add a control line that HLC handles correctly when
   one exists), then `COV repro -c N run rNN_short_name`. For syntax claims, check the BNF in
   Annex A first: a construct the grammar allows but HLC rejects is itself a bug. No repro and
   no log: the finding is `unverified: true`.
5. **Model facts.** `COV dump -c N <program> [--extra +define+X]` runs HLC on the program's
   command file; grep `hlc.log` in the dump folder and quote dump line numbers.
6. **Classify** every finding as BUG, TEST or OBS with `references/rules.md`; number BUG-n by
   clause, TEST-n and OBS-n in section 2 order.
7. **Write report.yaml** as `references/report-yaml.md` describes: `verdict` and the notes (no
   counts), `subclauses`, `requirements`, `programs`, `failed`/`skipped` (one entry per case that
   did not pass), `findings`, `not_checked`, `decisions`, `inputs_needed`, `interpretations`.
8. **Export and check.** `COV repro -c N run --baseline` (record each repro's messages), then
   `COV export -c N` (copies the run and the repros into the checkout, local paths removed). Set
   `run:` to the exported stamp. Run `SITE validate -c N` and fix every ERROR; read every
   WARNING and fix it unless it is intended (a test changed after the run is one).
9. **Finish** with a few lines: the files written, the verdict, and the inputs you still need from
   the user (`inputs_needed`). Tell the user to preview with `SITE serve` and to open a PR; do not
   commit, push or publish unless they ask.

## Refresh an existing report

1. `COV full -c N`, then `COV diff -c N --old <stamp>`, where `<stamp>` is `run:` in report.yaml
   (it must still be in the evidence folder; if not, compare with `run/` of the checkout by hand).
   The diff lists new, removed and changed programs (file hashes), changed results and cases, and
   HLC messages that appeared or disappeared.
2. `COV repro -c N run`: each repro prints SAME or CHANGED against its baseline.
3. Re-judge only what changed: `COV inventory -c N --only <programs>` for changed programs. A
   CHANGED repro means the bug may be fixed or different: re-run its program and dump, and
   decide. Unchanged entries keep their text.
4. Edit report.yaml in place, entry by entry: requirement and subclause statuses, program entries,
   `failed`/`skipped` (add new non-passing cases, remove those that pass now), findings (a fixed
   bug moves to `fixed` with the HLC version and the repro's new output; keep the other numbers).
   Do not rewrite unchanged entries: the PR diff is the review.
5. `COV repro -c N run --baseline`, `COV export -c N`, set `run:` to the new stamp, then
   `SITE validate -c N` and fix every ERROR.
6. Tell the user what changed, in a few lines.

## Migrate an old report

For a report that exists only as a Claude Doc or a PDF.

1. Get the old report's text. From a Claude Doc: save a full read (every page, see
   `references/docs-editing.md`), then `COV doc2txt <files> -o <evidence>/chapter-N/doc.txt`. From
   a PDF: `pdftotext -layout`; tables lose their structure, so check every row against the PDF.
2. Export the run the report was written against: `COV export -c N --run <its run snapshot>`
   (`state/doc.json` names it). If that snapshot is gone, run the chapter again and treat the
   migration as a refresh.
3. Transcribe every row into report.yaml without changing its meaning. Leave out what is now
   generated (counts, the scope table, the section 3 tables, the HLC messages of section 2) and
   anything that may not be published (`references/rules.md`, "Public content").
4. `SITE validate -c N`. A count the old report quoted that differs from the generated one is an
   error in the old report: tell the user which.
