---
name: lrm-coverage-report
description: Build or refresh the chapter-by-chapter IEEE 1800-2023 (SystemVerilog LRM) coverage and defect report for HLC and HLDB, from real build and run logs of the davtests suite. Use when the user asks for a "coverage report", "defect report", "LRM coverage", "conformance report" or "chapter N report", says "do chapter N", or asks to refresh, update or re-run the report for a chapter after HLC or the tests changed.
---

# LRM coverage and defect report

The report tells customers, before launch, which IEEE 1800-2023 requirements of one LRM clause
("chapter") HLC and its HLDB model meet. It answers: which requirements an existing test asserts
and which none does; for each asserted one, which test asserts it and what HLC reports; and which
HLC bugs exist, as a table that can be filed as GitHub issues. Every statement must come from a
log, model dump or repro that you ran or read in this session.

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

Below, `COV` means `python "${CLAUDE_SKILL_DIR}/scripts/cov.py" -e "<evidence folder>"`.
Run `COV init --suite ... --build ... --hlc ... --lrm-pdf ... --ninja ... --pdftotext ...` once,
and again whenever a path changes; it checks the paths and stores them in `settings.json`.
`COV <command> -h` documents every command.

## Before you start

1. Read `references/rules.md` (rules, classification, standing decisions) and
   `references/report-template.md` (the report's exact layout). Read
   `references/docs-editing.md` before writing to Claude Docs.
2. Get the chapter number from the user. Mode: **refresh** if
   `<evidence>/chapter-N/state/doc.json` exists or the user says refresh/update; else **new**.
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
   `lrm_clause.txt` (the clause text, for exact quotes). Turn the sentences into section 1
   rows: one row per testable requirement; informative subclauses are Not applicable. The
   coverage sheet, if the user has one, is a source of topic names only.
   Compare the subclause titles in `lrm_outline.txt` with the program names: when programs or
   fixture tags use another edition's numbers (chapter 7 names 7.4.6 tests `7.4.3_*`), write
   `chapter-N/clause_map.json` (`{"7.4.3_arrays_*": "7.4.6"}`, exact names or globs), then run
   `COV programs -c N` and `COV collect -c N --run <stamp>` again so `results.md` and
   `skeleton.md` count each program under its 2023 subclause (see rules.md, "Counting").
3. **Tests.** `COV inventory -c N` writes `inventory/<program>.txt`: fixture source with line
   numbers, the `.hlc` options, the test header and each case's assertions. Read them in
   batches of about ten programs, with each program's messages from `skeleton.md`, and fill
   the three judgment columns of section 2 (see the template). Note every candidate finding.
4. **Verify each candidate HLC bug with a minimal repro.** `COV repro -c N new rNN_short_name`,
   write the smallest `.sv` that shows it (add a control line that HLC handles correctly when
   one exists), then `COV repro -c N run rNN_short_name`. For syntax claims, check the BNF in
   Annex A first: a construct the grammar allows but HLC rejects is itself a bug. No repro and
   no log: the finding is UNVERIFIED and must say so.
5. **Model facts.** `COV dump -c N <program> [--extra +define+X]` runs HLC on the program's
   command file; grep `hlc.log` in the dump folder and quote dump line numbers.
6. **Classify** every finding as BUG, TEST or OBS with `references/rules.md`; number BUG-n by
   clause, TEST-n and OBS-n in section 2 order.
7. **Write the report** exactly as `references/report-template.md` lays it out: a Claude Doc
   when the Claude Docs tools are available (create it first, then fill each section), else
   `chapter-N/report.md`. One main tab only; no per-test-case tab.
8. **Check.** Read the whole doc back (every page, see `references/docs-editing.md`) and run
   `COV lint -c N <saved pages>`. It prints the status counts of sections 1 and 5 (rows of
   other clauses apart) and the repro count: the verdict and the section intros must quote
   exactly these. Fix every FLAG: abbreviated program names, cells that lean on another row
   ("Same ..."), italics that markdown made out of `_` or `*`, section 2 rows missing or
   unknown, a repro count that does not match `repro/`, more than 5 programs in a row.
9. **Save state.** Write `chapter-N/state/doc.json`:
   `{"doc_url", "project_id", "tab_node_id", "run_snapshot", "date", "hlc_version", "suite_commit"}`.
   Then `COV repro -c N run --baseline` to record each repro's messages at report time.
10. **Finish** with one line and the link, then the inputs you still need from the user
   (open items of section 7).

## Refresh an existing report

1. `COV full -c N`, then `COV diff -c N --old <run_snapshot from state/doc.json>`. The diff
   lists new, removed and changed programs (file hashes), changed results and cases, and HLC
   messages that appeared or disappeared.
2. `COV repro -c N run`: each repro prints SAME or CHANGED against its baseline.
3. Read the doc compactly: save a full read (every page) to files, then
   `COV doc2txt <files> -o <evidence>/chapter-N/doc.txt`, and read only the sections you change.
4. Re-judge only what changed: `COV inventory -c N --only <programs>` for changed programs. A
   CHANGED repro means the bug may be fixed or different: re-run its program and dump, and
   decide. Unchanged rows keep their text.
5. Update the doc in place, row by row: section 1 statuses, section 2 rows, section 3 numbers,
   section 4 (a fixed bug leaves the bug table and goes to a "Fixed since the last report"
   table with the HLC version and the repro's new output), sections 5 and 7, the verdict and
   the scope table (date, HLC version, suite commit). Do not rewrite unchanged sections.
6. Read the doc back and run `COV lint -c N <saved pages>`; fix every FLAG and check that the
   verdict quotes its counts.
7. Update `state/doc.json` (run_snapshot, date, versions) and re-baseline the repros with
   `COV repro -c N run --baseline`.
8. Tell the user what changed, in a few lines, with the link.
