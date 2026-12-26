# Coverage pages

Sources of the davtests coverage site: which IEEE 1800-2023 requirements HLC supports, chapter by
chapter, and how many unit tests assert them, published on the `gh-pages` branch. Nothing here is
generated automatically: a report changes only when someone updates it, and the site changes only
when someone publishes it.

## Layout

```
docs/coverage/
  shared.yaml                 text shared by every page (intro, method, statuses)
  mkdocs.yml                  base MkDocs configuration (theme, extensions)
  requirements.txt            the Python packages the tools need
  events_baseline.json        the HLC event table the reports' quoted messages are written against
  repros.json                 the HLC build the repro baselines were recorded with
  tools/covsite.py            fetch, validate, build, serve, publish
  tools/repros.py             run every repro with an HLC install, compare with or record its baseline
  tools/update_events.py      rewrite the quoted HLC messages after HLC renumbers or rewords events
  tools/new_tests.py          list the tests added or changed since each report was judged
  tools/draft_issues.py       draft davtests issues from the reports (files nothing)
  tools/private_terms.txt     patterns that must never be published
  assets/                     css and js copied into the site
  chapters/chapter-N/
    report.yaml               the judgment: one row per requirement of the clause, its status, the
                              programs that assert it, and the findings (each with its davtests issue)
    judged_cases.json         the result of every test case when the report was last judged
    clause_map.json           test programs counted under another subclause (lrm-coverage-report skill)
    run/                      the run the report was judged against (chapters written with the skill)
    repro/rNN_name/           a minimal repro: its .sv and .hlc files, and baseline.txt, the exit code and
                              messages HLC gave when the findings were last judged
  annexes-and-other-tests/    two reports next to the chapters, with their data: the annexes A to Q, and the
                              tests no chapter report covers. Not part of the site; see its README.md
  input/                      one regression run, fetched; not committed
  build/                      generated, not committed
```

`report.yaml` records the davtests commit it was judged against (`suite_commit`), and
`judged_cases.json` the case results of that run. Together they let `new_tests.py` tell what changed
since.

## Pages

- **Overview**: per chapter, the supported and partially supported requirements, the open issues and
  the unit tests (pass, skipped).
- **Chapter N**: one row per requirement: its status, the programs that assert it, its open issues.
- **Events index**: every event (diagnostic) of the HLC build used.
- **Regression status**: every regression test, its unit test results and the events it asserts.

Every page starts with the builds the results come from (davtests, HLC and HLDB versions, commits and
dates). Counts are never typed: they come from the regression run in `input/` and from `report.yaml`.

## Setup

Python 3.8 or later with the packages of `requirements.txt`, the GitHub CLI (`gh`, logged in) and git.
In a conda environment:

```
conda create -n ghpages python=3.12
conda activate ghpages
pip install -r docs/coverage/requirements.txt
```

`covsite.py fetch` finds `gh` on PATH or in the `GH` environment variable. `new_tests.py` and
`draft_issues.py` find git on PATH or in the `GIT` environment variable. All commands below run
from the repository root.

## Rebuilding the site from a new regression run

Use this when only the results changed: a new HLC build or new tests, and the reports are kept as
they are.

1. Run the hlc workflow (build and regression) and note the run id of its davtests regression run
   (the number in the run's URL).
2. Fetch the run, check and preview:

   ```
   python docs/coverage/tools/covsite.py fetch --run-id <id>
   python docs/coverage/tools/covsite.py validate
   python docs/coverage/tools/covsite.py serve                  # http://127.0.0.1:8000
   ```

   `fetch` downloads the run's Summary and C++ test artifacts, the davtests issues and, if your `gh`
   can read the HLC and HLDB repositories, their versions and dates. `fetch --issues` refreshes only
   the issues. `fetch --summary <zip or folder> --cpp-tests <zip or folder>` uses artifacts that are
   already on disk.
3. Publish: `python docs/coverage/tools/covsite.py publish --push` (or `publish`, then
   `git push origin gh-pages`).

The same is available as the manually started "Coverage pages" workflow (Actions tab; give the run
id, tick "Publish" to push). In the workflow the HLC and HLDB versions and dates stay empty: its
token cannot read those repositories. GitHub Pages serves the `gh-pages` branch (repository settings,
Pages, "Deploy from a branch").

## Updating the reports for a new run

The counts follow the run by themselves; the judgments (statuses, asserting programs, findings, quoted
HLC messages) do not. After fetching a run (steps 1-2 above):

1. **Events.** When HLC renumbered or reworded events, bring the quoted messages up to date:

   ```
   python docs/coverage/tools/update_events.py --dry-run      # lists what would change
   python docs/coverage/tools/update_events.py
   ```

   Each tag, code and event name in the reports is rewritten in place, and `events_baseline.json`
   becomes the run's table. Review the diff. A quote listed as "TAG ONLY" kept its old wording because
   it no longer matches the event's message (a shortened or partial quote); fix it by hand if needed.
2. **New and changed tests.** List what changed since each report was judged:

   ```
   python docs/coverage/tools/new_tests.py -o new_tests.md    # all chapters; -c N ... for some
   ```

   Per chapter it lists the test programs and cases added, changed or removed between the report's
   `suite_commit` and `origin/master` (`--to` for another commit), each case's result in the run,
   the events each program expects, and the requirements of the same clause. It also lists the
   cases whose result changed since the report was judged (`judged_cases.json`): a skipped case that
   passes now may mean a bug is fixed. The run in `input/` should be of the commit given in `--to`;
   cases added after the run's commit show as "not run".
3. **Repros.** Run every repro with the HLC install of the run (its `bin` and `lib`; nothing is
   built):

   ```
   python docs/coverage/tools/repros.py --hlc <hlc install>     # -c N ... for some chapters
   ```

   Each repro prints SAME or CHANGED against its `baseline.txt`; `build/repros/changed.md` shows the
   changed ones with their diffs. Messages are compared without file paths, `[debug]` lines and the
   top-module notes. A CHANGED repro may only be reworded (new event codes or text): check the
   finding that cites it, and re-judge it when HLC's behaviour changed (a bug fixed, partly fixed, or
   a new one). Quote the new messages in the finding's `actual` and the rows' `hlc_reports`.
4. **Edit `report.yaml`** for what the survey shows, entry by entry, and open the tests it points at
   to see what they assert:
   - a requirement a new test asserts: add the program to `asserted_by` (at most 5; a glob such as
     `28.3--*` counts as one), set `status` and `hlc_reports` (quote the message the test expects);
   - to name the cases that assert it, write `asserted_note` as segments separated by `;`, each
     `program (Case1, Case2)` with the cases' `TEST_F` names. Each program gets one line of the
     "Asserted by" column, its cases linked to their lines in the test file (at most three, then
     "..."). `program (other text)` adds the text to the program's line; any other segment is shown
     as text;
   - a skipped case that asserts the standard: the requirement is Partially supported or Not
     supported, with a BUG finding (`covered_by` names the skipped case);
   - a bug that is gone: add `fixed: "Run <n> (HLC <version>, <commit>): <how you know>"` to the
     finding, remove its id from the requirements' `findings` and the subclauses' `bugs`, and update
     their statuses. Keep its number; never reuse it.
   - A subclause is Supported when none of its rows has an open bug and at least one is Supported,
     Partially supported when an open bug affects it.
5. **Record the new baseline**, once every chapter is updated: set `suite_commit` in each
   `report.yaml` to the commit the survey compared with, and write the run's results and the
   repros' messages (`--hlc-commit` names the HLC commit of the install, for `repros.json`):

   ```
   python docs/coverage/tools/new_tests.py --snapshot
   python docs/coverage/tools/new_tests.py                     # should now report no changes
   python docs/coverage/tools/repros.py --hlc <hlc install> --baseline --hlc-commit <sha>
   ```
6. `covsite.py validate`, `serve`, review, then open a PR. `validate` warns about an `asserted_note`
   that names a program or test case that no longer exists (renamed or removed): fix the note. Then
   open a PR with `report.yaml`, `judged_cases.json`, the repro baselines, `repros.json`
   and `events_baseline.json`, and publish after it is merged.

To re-judge one chapter from scratch (new build, new repros), ask Claude to "refresh the chapter N
report" (the `lrm-coverage-report` skill).

## Issue drafts

```
python docs/coverage/tools/draft_issues.py -o <folder outside the repository> [-c N ...]
```

writes `chapter-N.md` and `drafts.json` in that folder: one Bug per open BUG finding (with its repro
and HLC's messages), one Task per TEST finding, and one Task per subclause with requirements no test
asserts. Fixed findings are left out. Nothing is filed: review the drafts, open the issues you keep,
label each `chapter-N`, and put its number in the finding (`issue: <number>`) so the Overview
counts it.

## What may be published

davtests is public; HLC and HLDB are not. Describe what HLC does (its messages, the model it
builds), never how: no internal class, pass, source file, private repository or issue, local
path or working-copy name. `validate` fails on anything in `tools/private_terms.txt`; extend
that list when a new private name comes up. Quote the standard briefly, with its clause number.
The same holds for issue drafts: read them before filing.
