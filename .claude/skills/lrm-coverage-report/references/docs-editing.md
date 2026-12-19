# Writing the report as a Claude Doc

Use these notes with the Claude Docs tools (`batch`, `read`, `update`, `delete`, `guide`). When
the tools are not available, write `<evidence>/chapter-N/report.md` with the same layout.

- **New doc.** Follow the Docs server's own instructions: the first call creates the skeleton
  (title and one `pending` block per section; no byline, no date chip, no author mention). Then read `guide(["topic.index"])` once and
  fill each section by replacing its pending block. Use one main tab only.
- **Big reads.** A full `read` (`{"kind":"view"}`) of a report is larger than one tool result.
  Let it be saved to a file, then run `cov.py doc2txt <saved files> -o <evidence>/chapter-N/doc.txt`.
  That gives one line per block or table row, with the block id and its `h` hash, which is
  what a guarded edit needs. Use `{"kind":"view","outline":true}` to list block ids cheaply.
  Read payload kinds are only `view`, `search` and `history`.
- **Paged reads.** A big read stops early: its reply has `complete: false`, a
  `<gap cap='true' from=.../>` (often inside a long table) and a `next` payload. Send `next`
  verbatim as the next read until a reply is complete, and pass every page, in order, to
  `doc2txt` and `lint`; both merge the pages and say INCOMPLETE when one is missing. A page
  small enough to come back inline is not saved to a file: write its JSON to a file in the
  scratchpad, or read that part with `{"kind":"view","parentId":"<table id>"}` and check it
  by eye. Never count statuses or rows from an incomplete read.
- **Edits.** Use `update` with `engine: "prose"` and `payload.ops`. A whole-block `replace` or
  `delete` needs `ifHash` (the block's `h`) and `ifRev` (the rev of the read that showed it).
  `"as":"text"` rewords a block and keeps its heading level; `"as":"markdown"` re-creates it.
  Ids in calls are always full: prefix the short `.123` ids with the session prefix printed
  in full above them (for example `a1b2c3d4e5f.123`).
- **Tables.** Replace a whole table with one markdown table (`"as":"markdown"` on the table
  id). Cells cannot hold line breaks, `<br>` or lists: separate items with " • ". A cell's
  paragraph has its own id and `h` (doc2txt shows only rows: take the cell ids from the raw
  read); reword it with `replace` on that id, guarded with its `h`.
- **Underscores and asterisks.** Even `"as":"text"` reads `_..._` and `*...*` as emphasis, so
  `7.9.5_arrays_last • 7.9.6_arrays_next` or `7.4.6_*, 7.4.3_*` comes out partly italic. Write
  program names with `"as":"markdown"` and escape them (`7.9.5\_arrays\_last`), and put globs
  in code spans (`` `7.4.6_*` ``). `cov.py lint` flags any italic it finds.
- **Bold and code in a block.** Rewording a block that holds bold or code with `"as":"text"`
  can drop or stretch the marks: send `"as":"markdown"` and spell them (`**...**`, `` `...` ``).
- **Suggestions.** The Docs server may say a doc "takes suggestions" and explain when to lay
  changes as suggestions; follow it. When you do edit directly (a refresh, or the user asked
  for the change to be made), say so in your reply, and that the doc history holds the
  previous version.
- **Headings.** Section titles are level 2, subsections level 3, per-bug evidence level 4
  (`set` with `"attrs":{"heading":4}` changes a level in place).
- **Tabs.** Remove a tab by deleting its file (`delete` with `ref {"object":"file","id":...}`),
  never its body. Remove any mention chip that links to it first.
- **Batching.** Several ops can go in one `update`; they apply in order. Send big tables in
  separate calls so one refusal does not drop everything.
- **After writing**, record the doc URL, project id and tab node id in
  `chapter-N/state/doc.json` so a refresh can find the doc again.
