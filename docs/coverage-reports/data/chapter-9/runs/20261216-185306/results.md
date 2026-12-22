| Clause | Programs | Cases | PASS | FAIL | SKIPPED | BUILD ERROR | CRASH |
|---|---|---|---|---|---|---|---|
| 9.2.1 | 1 | 14 | 14 | 0 | 0 | 0 | 0 |
| 9.2.2.1 | 1 | 19 | 19 | 0 | 0 | 0 | 0 |
| 9.2.2.2 | 1 | 26 | 26 | 0 | 0 | 0 | 0 |
| 9.2.2.3 | 1 | 32 | 32 | 0 | 0 | 0 | 0 |
| 9.2.2.4 | 1 | 34 | 34 | 0 | 0 | 0 | 0 |
| 9.2.3 | 1 | 14 | 14 | 0 | 0 | 0 | 0 |
| 9.3.1 | 2 | 27 | 27 | 0 | 0 | 0 | 0 |
| 9.3.2 | 3 | 48 | 48 | 0 | 0 | 0 | 0 |
| 9.3.3 | 3 | 12 | 12 | 0 | 0 | 0 | 0 |
| 9.3.4 | 2 | 4 | 4 | 0 | 0 | 0 | 0 |
| 9.3.5 | 3 | 7 | 7 | 0 | 0 | 0 | 0 |
| 9.4.1 | 3 | 7 | 7 | 0 | 0 | 0 | 0 |
| 9.4.2 | 5 | 34 | 29 | 0 | 5 | 0 | 0 |
| 9.4.2.1 | 2 | 12 | 12 | 0 | 0 | 0 | 0 |
| 9.4.2.2 | 1 | 5 | 5 | 0 | 0 | 0 | 0 |
| 9.4.2.3 | 1 | 5 | 5 | 0 | 0 | 0 | 0 |
| 9.4.2.4 | 1 | 5 | 5 | 0 | 0 | 0 | 0 |
| 9.4.3 | 1 | 5 | 5 | 0 | 0 | 0 | 0 |
| 9.4.5 | 7 | 21 | 21 | 0 | 0 | 0 | 0 |
| 9.6.1 | 1 | 21 | 21 | 0 | 0 | 0 | 0 |
| 9.6.2 | 2 | 39 | 39 | 0 | 0 | 0 | 0 |
| 9.6.3 | 1 | 20 | 20 | 0 | 0 | 0 | 0 |
| 9.7 | 4 | 41 | 39 | 0 | 2 | 0 | 0 |
| **Total** | **48** | **452** | **445** | **0** | **7** | **0** | **0** |

## Cases not passing

| Program | Case | Status | Message |
|---|---|---|---|
| 9.4.2--event_control_edge | EventControlEdgeTest.RuntimeToggleShouldFlipAButHlcCannotSimulate | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-9/9.4.2--event_control_edge/test_9.4.2--event_control_edge.cpp:205 / HLC has no simulator (see .claude/hlc_overview.md); the effect of a 'clk' transition toggling 'a' via '~a' can only be observed at runtime, not on the elaborated UHDM graph. |
| 9.4.2--event_control_negedge | EventControlNegedgeTest.RuntimeToggleShouldFlipAButHlcCannotSimulate | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-9/9.4.2--event_control_negedge/test_9.4.2--event_control_negedge.cpp:176 / HLC has no simulator (see .claude/hlc_overview.md); the effect of a negedge toggling 'a' via '~a' can only be observed at runtime, not on the elaborated UHDM graph. |
| 9.4.2--event_control_posedge | EventControlPosedgeTest.RuntimeToggleShouldFlipAButHlcCannotSimulate | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-9/9.4.2--event_control_posedge/test_9.4.2--event_control_posedge.cpp:177 / HLC has no simulator (see .claude/hlc_overview.md); the effect of a posedge toggling 'a' via '~a' can only be observed at runtime, not on the elaborated UHDM graph. |
| 9.4.2--event_control_sim | EventControlSimTest.IFinalValueShouldBeThreeButHlcCannotSimulate | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-9/9.4.2--event_control_sim/test_9.4.2--event_control_sim.cpp:246 / HLC has no simulator (see .claude/hlc_overview.md); the source's runtime :assert: checks (i reaching 1, 2, then 3, and $time reaching 5, 10, 12, 15) cannot be observed on the compiled UHDM graph. |
| 9.4.2--event_control_sim_minimal | EventControlSimMinimalTest.IFinalValueShouldBeOneButHlcCannotSimulate | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-9/9.4.2--event_control_sim_minimal/test_9.4.2--event_control_sim_minimal.cpp:209 / HLC has no simulator (see .claude/hlc_overview.md); the source's runtime :assert: checks (i reaching 1, $time reaching 5) cannot be observed on the compiled UHDM graph. |
| 9.7--process_cls_kill | ProcessClsKillTest.FourTopLevelStatementsForkThenWaitThenAwaitThenConditionalKill | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-9/9.7--process_cls_kill/test_9.7--process_cls_kill.cpp:180 / This test chains several any_cast steps (Task::getStmt() -> flatten -> ForeachStmt/MethodTaskCall/IfStmt across four top-level statements); which link breaks is not confirmable from a pass/fail result alone, and no further header lead distinguishes the possibilities, so this is left o |
| 9.7--process_cls_suspend_resume | ProcessClsSuspendResumeTest.FiveTopLevelStatementsForkWaitResumeAwaitConditionalKill | SKIPPED | D:/Apotelle/davtests/out/master-wt/hlc/Google/chapter-9/9.7--process_cls_suspend_resume/test_9.7--process_cls_suspend_resume.cpp:195 / This test chains several any_cast steps (Task::getStmt() -> flatten -> ForeachStmt/MethodTaskCall/IfStmt across five top-level statements); which link breaks is not confirmable from a pass/fail result alone, and no further header lead distinguishes the possibilitie |
