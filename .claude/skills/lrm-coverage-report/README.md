# lrm-coverage-report

A Claude Code plugin with one skill. It builds, or refreshes, a chapter-by-chapter coverage and
defect report of HLC and its HLDB model against IEEE 1800-2023 (the SystemVerilog LRM), from
real build and run logs of the davtests suite. Ask Claude "make the coverage report for chapter
7" or "refresh the chapter 6 report".

The report is `docs/coverage/chapters/chapter-N/report.yaml` in the davtests checkout. The
repository's `docs/coverage/tools/covsite.py` turns the reports into the public coverage site
(GitHub Pages); see `docs/coverage/README.md` for publishing. The skill never commits, pushes or
publishes: you review its changes as a PR and publish yourself.

The skill runs the mechanical work through `scripts/cov.py`: build and run the chapter's test
programs, collect results and HLC messages, extract the clause's requirements from the LRM PDF,
run minimal repros, compare a new run with the last one, and export a run into the repository.
Claude does the judgment: what each test asserts against the LRM, and whether a finding is an HLC
bug, a test defect or an observation. A refresh only re-checks what changed since the last report.

## What you need

- Claude Code (CLI, desktop app or IDE extension) with this plugin installed.
- Python 3.8 or later (standard library only for `cov.py`; `covsite.py` needs the packages of
  `docs/coverage/requirements.txt`).
- A davtests checkout and its configured CMake/Ninja test build tree, an HLC install
  (`bin`, `lib`), `ninja`, and `pdftotext` (poppler; Git for Windows has one).
- Your own copy of the IEEE 1800-2023 PDF. It is not included.

## Install

**From a shared folder or git repository (recommended).** This folder is also a one-plugin
marketplace named `apotell-tools`:

```
claude plugin marketplace add <path or git URL of this folder>
claude plugin install lrm-coverage-report@apotell-tools
```

Inside a Claude Code session the same works with `/plugin marketplace add ...` and
`/plugin install ...`. To get a newer version later:
`claude plugin marketplace update apotell-tools` and
`claude plugin update lrm-coverage-report@apotell-tools`, then restart Claude Code.

**From a zip.** Unzip it so that this README sits at
`%USERPROFILE%\.claude\skills\lrm-coverage-report\README.md` (Windows) or
`~/.claude/skills/lrm-coverage-report/README.md`. It loads in the next session as
`lrm-coverage-report@skills-dir`. To update, replace the folder.

## Configure

Set your paths once (use the plugin id you installed: `lrm-coverage-report@apotell-tools` or
`lrm-coverage-report@skills-dir`):

```
claude plugin configure lrm-coverage-report@apotell-tools
```

shows the options and which are unset. To set them, pipe a JSON object of strings to
`claude plugin configure <id> --values-stdin`:

```json
{"suite_dir": "D:/work/davtests", "build_dir": "D:/work/davtests/out/tests",
 "hlc_dir": "D:/work/hlc-install", "lrm_pdf": "D:/docs/IEEE-1800-2023.pdf",
 "evidence_dir": "D:/work/coverage-report", "ninja": "ninja",
 "pdftotext": "C:/Program Files/Git/ucrt64/bin/pdftotext.exe"}
```

`/plugin` inside a session does the same. If an option is missing, the skill asks for it.

## Use

- New report: "Make the LRM coverage report for chapter 7."
- Refresh after a new HLC or test changes: "Refresh the chapter 6 report."
- Bring an old Claude Doc or PDF report into the repository: "Migrate the chapter 5 report."

Each chapter's raw evidence stays in `<evidence_dir>/chapter-N/`, outside the repository: run
snapshots (`runs/`), the LRM extract, per-program inventories, model dumps and repros with their
baselines. `cov.py export` copies what the page needs (results, HLC messages, repros, with local
paths removed) into `docs/coverage/chapters/chapter-N/`. Before it finishes, the skill runs
`covsite.py validate`, which checks report.yaml against the exported run and refuses anything
private.

If a chapter's programs are named after IEEE 1800-2017 subclause numbers, the skill writes
`<suite>/docs/coverage/chapters/chapter-N/clause_map.json` (for example `{"7.4.3_arrays_*": "7.4.6"}`) so that every count
uses the 2023 subclause.

## Files

| Path | What it is |
|---|---|
| `SKILL.md` | The procedure Claude follows (new report, refresh, migration) |
| `references/rules.md` | Evidence rules, finding classes, statuses, standing decisions, public content |
| `references/report-yaml.md` | Every field of report.yaml, and what the site generates |
| `references/docs-editing.md` | Reading an old Claude Doc report (migration only) |
| `scripts/cov.py` | Build, run, collect, diff, LRM extract, inventory, dump, repros, export; doc2txt and lint for migration |
| `.claude-plugin/` | Plugin and marketplace manifests |

## Changes

- 2.0.0: the report is report.yaml in the davtests checkout, published as GitHub Pages by
  `docs/coverage/tools/covsite.py`, which computes every count; `cov.py export` copies a run and
  its repros into the checkout; Claude Docs are only read, to migrate old reports;
  `report-template.md` is replaced by `report-yaml.md`; rules for public content.
- 1.1.1: HLC messages that continue on an indented second line ("previous key", "closing
  label", "base declaration") are now quoted whole; `repro run` clears the old `out/hlc.log`
  first, because HLC appends to it; `doc2txt -o` accepts a bare file name. Pass `--extra -d db`
  as separate words: one quoted argument is ignored by HLC.
- 1.1.0: clause maps for programs named after another edition's numbers; `lint` checks of the
  written report; paged doc reads merged by `doc2txt`; rules for requirements of other
  clauses, self-contained table cells and the section 3 and 4 layout (from the chapter 7
  review).
- 1.0.0: first version (chapters 5 and 6).
