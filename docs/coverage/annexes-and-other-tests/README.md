# Reports on the annexes and on the tests outside the chapters

Two reports that complete the chapter reports in `docs/coverage/chapters`, and the data they were made from.
Both describe HLC 1.84 (built Dec 24 2026) on Windows 11 and davtests at commit 1d60d34fe.

| File | What it is |
|---|---|
| annexes.md, Annexes A to Q Coverage report.pdf | What davtests covers of the annexes A to Q of IEEE 1800-2023 |
| other-tests.md, Tests outside the coverage reports.pdf | The 4,859 tests, the support files and the source files that no chapter report covers, and what they are for |
| tests-outside-reports.csv | One line for each of these tests: purpose, clause, results |
| data/ | The results and scripts behind both reports |

The coverage web pages do not use this folder: covsite.py builds them from `docs/coverage/chapters` only.

## The data

Every number in the reports is computed from these files by `data/report/annex_report.py` and `data/report/other_tests_report.py`.

| Folder in data | What it holds |
|---|---|
| state | For each report: date, HLC version, suite commit, and the report it replaces |
| golden | The run of the 6,495 golden-log tests: final.json has the result of each test, results/ the result of each part of the run, diffs/ and new-logs.zip the 202 new logs whose text is not identical to the stored log |
| gtest | The run of the 2,546 C++ programs: gtest.json has every program with its cases, run-logs.zip the log, XML report and exit code of each program |
| data | logs.0.json to logs.3.json: for each test, its error and warning messages and the node kinds of its syntax tree |
| annex | Annex report: the use of each production, keyword, directive, class method and header constant |
| rest | Report on the other tests: purposes, groups, repeated tests, unused files, skipped cases with their gaps, chapter programs no report names, message coverage, suite tests run again with -sverilog |
| unskip | The run of the 138 programs with their skips switched off: results.json, byhand.json for 13 cases that unskip.py leaves out, run-logs.zip |
| repro | Ten small repros, each with its command file and the messages of HLC in baseline.txt. r01: the nesting depth at which HLC on Windows overflows its stack. r02: an output port under `default_nettype none`. r03: the last arguments of `$setuphold`. r04 to r10: legal code that HLC rejects; r06 also has a table of all keywords by version |
| report | The scripts that write the two reports |

Left out: the text of the standard (the scripts read it from a PDF-to-text copy), HLC's databases, and the syntax trees of the extra runs.
Paths of the computer that made the reports are replaced: `<davtests>` is the checkout, `<home>` the user folder, `<cmake>`, `<ninja>` and `<llvm>` the tools.

## Making the reports again

The scripts find the checkout by their own place in it, so copy `data` to `out/coverage-report/v2` (ignored by git) and run them there.
They need an HLC install in `build` and the C++ programs in `out/build-v2/bin`.

1. `golden/run_shards.sh`, then `golden/final.py`: run the golden-log tests and compare the logs.
2. `gtest/run_gtests.py`: run the C++ programs.
3. `extra_trees.py`, `extra_scan.py`: run the tests without a syntax tree once more with `-d ast`.
4. `scan_logs.py <part> 4` for the parts 0 to 3: collect messages and syntax trees.
5. Annex report: `annex/productions.py`, `annex/items.py`, `annex/bytext.py`, `annex/bytext2.py`, `annex/varports.py`, `annex/finish_number.py`, `annex/grammar.py`, `annex/kwerrors.py`, `annex/methods.py`, `annex/headers.py <PDF of the standard>`, then `report/annex_report.py`.
6. Report on the other tests: `rest/skips.py`, `unskip/build.sh`, `unskip/run.py`, `unskip/byhand.py`, `rest/skips_now.py`, `rest/skip_lines.py`, `rest/files.py`, `rest/dupes.py`, `rest/named.py`, `rest/excluded.py`, `rest/sv_rerun.py`, `rest/build.py`, then `report/other_tests_report.py`.

`rest/files.py` and `annex/finish_number.py` read the syntax trees that step 3 stores; these are not in this folder.
The purposes of the tests (`rest/purpose`) and the gaps behind the skipped cases (`rest/gaps`) were written by reading the tests, their logs and the standard; no script makes them.
