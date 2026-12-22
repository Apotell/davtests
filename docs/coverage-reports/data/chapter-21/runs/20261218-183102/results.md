| Clause | Programs | Cases | PASS | FAIL | SKIPPED | BUILD ERROR | CRASH |
|---|---|---|---|---|---|---|---|
| 21.2.1 | 4 | 45 | 44 | 0 | 1 | 0 | 0 |
| 21.2.2 | 1 | 9 | 9 | 0 | 0 | 0 | 0 |
| 21.2.3 | 1 | 6 | 6 | 0 | 0 | 0 | 0 |
| 21.3.1 | 1 | 10 | 10 | 0 | 0 | 0 | 0 |
| 21.3.2 | 6 | 93 | 93 | 0 | 0 | 0 | 0 |
| 21.3.4.1 | 2 | 26 | 26 | 0 | 0 | 0 | 0 |
| 21.3.4.2 | 1 | 14 | 14 | 0 | 0 | 0 | 0 |
| 21.3.4.3 | 2 | 25 | 25 | 0 | 0 | 0 | 0 |
| 21.3.4.4 | 1 | 12 | 12 | 0 | 0 | 0 | 0 |
| 21.3.5 | 1 | 15 | 15 | 0 | 0 | 0 | 0 |
| 21.3.6 | 1 | 14 | 14 | 0 | 0 | 0 | 0 |
| 21.3.7 | 1 | 19 | 19 | 0 | 0 | 0 | 0 |
| 21.3.8 | 1 | 13 | 13 | 0 | 0 | 0 | 0 |
| 21.4 | 2 | 22 | 22 | 0 | 0 | 0 | 0 |
| 21.6 | 2 | 22 | 22 | 0 | 0 | 0 | 0 |
| 21.7.1 | 1 | 14 | 14 | 0 | 0 | 0 | 0 |
| 21.7.3 | 1 | 15 | 15 | 0 | 0 | 0 | 0 |
| **Total** | **29** | **374** | **373** | **0** | **1** | **0** | **0** |

## Cases not passing

| Program | Case | Status | Message |
|---|---|---|---|
| 21.2--write | WriteTaskTest.WriteOmitsTheTrailingNewlineDisplayWouldAdd | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-21/21.2--write/test_21.2_write.cpp:193 / IEEE 1800-2023 Sec 21.2.1: '$write' is identical to '$display' except that it does not automatically append a new line to its output. HLC is a static compiler/elaborator with no simulated console/output stream to inspect here; the SysTaskCall node for '$write' carries only its name string and argument li |
