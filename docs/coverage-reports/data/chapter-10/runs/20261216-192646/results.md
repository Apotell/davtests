| Clause | Programs | Cases | PASS | FAIL | SKIPPED | BUILD ERROR | CRASH |
|---|---|---|---|---|---|---|---|
| 10.3 | 1 | 10 | 10 | 0 | 0 | 0 | 0 |
| 10.3.1 | 2 | 18 | 18 | 0 | 0 | 0 | 0 |
| 10.3.2 | 1 | 9 | 9 | 0 | 0 | 0 | 0 |
| 10.3.3 | 2 | 17 | 17 | 0 | 0 | 0 | 0 |
| 10.3.4 | 1 | 2 | 2 | 0 | 0 | 0 | 0 |
| 10.4.1 | 1 | 11 | 10 | 0 | 1 | 0 | 0 |
| 10.4.2 | 1 | 8 | 8 | 0 | 0 | 0 | 0 |
| 10.6.1 | 1 | 13 | 12 | 0 | 1 | 0 | 0 |
| 10.6.2 | 1 | 13 | 12 | 0 | 1 | 0 | 0 |
| 10.7 | 1 | 4 | 4 | 0 | 0 | 0 | 0 |
| 10.9.1 | 1 | 1 | 1 | 0 | 0 | 0 | 0 |
| 10.11 | 1 | 4 | 4 | 0 | 0 | 0 | 0 |
| **Total** | **14** | **110** | **107** | **0** | **3** | **0** | **0** |

## Cases not passing

| Program | Case | Status | Message |
|---|---|---|---|
| 10.4.1--blocking-assignment | BlockingAssignmentTest.RuntimeBlockingAssignmentValuesRequireSimulation | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-10/10.4.1--blocking-assignment/test_10.4.1_blocking-assignment.cpp:203 / This harness only compiles/elaborates 10.4.1--blocking-assignment.sv; it does not run a simulator, so the actual runtime values of a/b after 'a = 1; b = a;' cannot be observed here. Its own $display format string documents the expected relationship. |
| 10.6.1--assign-deassign | AssignDeassignTest.RuntimeAssignDeassignOverrideRequiresSimulation | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-10/10.6.1--assign-deassign/test_10.6.1_assign-deassign.cpp:303 / This harness only compiles/elaborates 10.6.1--assign-deassign.sv; it does not run a simulator, so whether the procedural continuous 'assign'/'deassign' on q actually overrides the 'always @(posedge clk) q <= d;' drive at runtime cannot be observed here. |
| 10.6.2--force-release | ForceReleaseTest.RuntimeForceReleaseOverrideRequiresSimulation | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-10/10.6.2--force-release/test_10.6.2_force-release.cpp:293 / This harness only compiles/elaborates 10.6.2--force-release.sv; it does not run a simulator, so whether 'force'/'release' on q actually overrides the 'always @(posedge clk) q <= d;' drive at runtime cannot be observed here. |
