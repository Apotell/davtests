# Reading an old report from Claude Docs (migration only)

Chapter reports used to be written as Claude Docs. They now live in the davtests checkout as
`docs/coverage/chapters/chapter-N/report.yaml`; use these notes only to read an old doc while
migrating it (SKILL.md, "Migrate an old report"). Never write a report to Claude Docs.

- **Finding the doc.** `<evidence>/chapter-N/state/doc.json` holds `doc_url`, `project_id`,
  `tab_node_id` and `run_snapshot` (the run the doc was written against).
- **Big reads.** A full `read` (`{"kind":"view"}`) of a report is larger than one tool result.
  Let it be saved to a file, then run `cov.py doc2txt <saved files> -o <evidence>/chapter-N/doc.txt`.
  That gives one line per block or table row. Use `{"kind":"view","outline":true}` to list block
  ids cheaply. Read payload kinds are only `view`, `search` and `history`.
- **Paged reads.** A big read stops early: its reply has `complete: false`, a
  `<gap cap='true' from=.../>` (often inside a long table) and a `next` payload. Send `next`
  verbatim as the next read until a reply is complete, and pass every page, in order, to
  `doc2txt`; it merges the pages and says INCOMPLETE when one is missing. A page small enough to
  come back inline is not saved to a file: write its JSON to a file in the scratchpad. Never
  migrate from an incomplete read.
- **Cells.** Items inside a cell were separated with a bullet character; in report.yaml separate
  them with ` &bull; ` in one string, or make them a list where the field is a list
  (`asserted_by`, `findings`).
- **Do not edit the old doc.** It stays as it is; its history is the record of the old report.
