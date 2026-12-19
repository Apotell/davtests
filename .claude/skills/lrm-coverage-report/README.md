# lrm-coverage-report

A Claude Code plugin with one skill. It builds, or refreshes, a chapter-by-chapter coverage and
defect report of HLC and its HLDB model against IEEE 1800-2023 (the SystemVerilog LRM), from
real build and run logs of the davtests suite. Ask Claude "make the coverage report for chapter
7" or "refresh the chapter 6 report".

The skill runs the mechanical work through `scripts/cov.py`: build and run the chapter's test
programs, collect results and HLC messages, extract the clause's requirements from the LRM PDF,
run minimal repros and compare a new run with the last one. Claude does the judgment: what each
test asserts against the LRM, and whether a finding is an HLC bug, a test defect or an
observation. A refresh only re-checks what changed since the last report.

For internal use only: it describes the behaviour of private HLC builds. Do not publish it.

## What you need

- Claude Code (CLI, desktop app or IDE extension) with this plugin installed.
- Python 3.8 or later (standard library only).
- A davtests checkout and its configured CMake/Ninja test build tree, an HLC install
  (`bin`, `lib`), `ninja`, and `pdftotext` (poppler; Git for Windows has one).
- Your own copy of the IEEE 1800-2023 PDF. It is not included.
- Optional: the Claude Docs connector on claude.ai, to write the report as a shared doc.
  Without it the report is written to `chapter-N/report.md` in the evidence folder.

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

Each chapter's evidence goes to `<evidence_dir>/chapter-N/`: run snapshots (`runs/`), the LRM
extract, per-program inventories, model dumps, repros with their baselines, and
`state/doc.json`, which tells a later refresh where the report is.

If a chapter's programs are named after IEEE 1800-2017 subclause numbers, the skill writes
`chapter-N/clause_map.json` (for example `{"7.4.3_arrays_*": "7.4.6"}`) so that every count
uses the 2023 subclause. Before it finishes, it reads the report back and runs
`cov.py lint`, which prints the status counts the verdict must quote and flags abbreviated
program names, cells that lean on another row, stray italics and a wrong repro count.

## Files

| Path | What it is |
|---|---|
| `SKILL.md` | The procedure Claude follows (new report and refresh) |
| `references/rules.md` | Evidence rules, finding classes, statuses, standing decisions |
| `references/report-template.md` | The report's sections, intros and table columns |
| `references/docs-editing.md` | How to write the report as a Claude Doc |
| `scripts/cov.py` | Build, run, collect, diff, LRM extract, inventory, dump, repros, doc2txt, lint |
| `.claude-plugin/` | Plugin and marketplace manifests |

## Changes

- 1.1.1: HLC messages that continue on an indented second line ("previous key", "closing
  label", "base declaration") are now quoted whole; `repro run` clears the old `out/hlc.log`
  first, because HLC appends to it; `doc2txt -o` accepts a bare file name. Pass `--extra -d db`
  as separate words: one quoted argument is ignored by HLC.
- 1.1.0: clause maps for programs named after another edition's numbers; `lint` checks of the
  written report; paged doc reads merged by `doc2txt`; rules for requirements of other
  clauses, self-contained table cells and the section 3 and 4 layout (from the chapter 7
  review).
- 1.0.0: first version (chapters 5 and 6).
