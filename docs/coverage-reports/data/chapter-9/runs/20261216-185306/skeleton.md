| Program · cases | Asserts, in line with the LRM | Asserts against or differently from the LRM | HLC messages in the run log | Known issues |
|---|---|---|---|---|
| 9.2.1--initial · 14/14 | ? | ? | none | ? |
| 9.2.2.1--always · 19/19 | ? | ? | none | ? |
| 9.2.2.2--always_comb · 26/26 | ? | ? | none | ? |
| 9.2.2.3--always_latch · 32/32 | ? | ? | none | ? |
| 9.2.2.4--always_ff · 34/34 | ? | ? | none | ? |
| 9.2.3--final · 14/14 | ? | ? | none | ? |
| 9.3.1--sequential_block · 24/24 | ? | ? | none | ? |
| misplaced_declaration · 3/3 | ? | ? | `[ERR:CP5887] 31:9: Explicit static or automatic required for x.` • `[ERR:CP5885] 23:9: Declaration must precede statements in begin.` • `[ERR:CP5885] 28:9: Declaration must precede statements in f.` | ? |
| 9.3.2--parallel_block_join · 16/16 | ? | ? | none | ? |
| 9.3.2--parallel_block_join_any · 16/16 | ? | ? | none | ? |
| 9.3.2--parallel_block_join_none · 16/16 | ? | ? | none | ? |
| 9.3.3--block_start_finish · 4/4 | ? | ? | none | ? |
| 9.3.3--event · 5/5 | ? | ? | none | ? |
| 9.3.3--fork_return · 3/3 | ? | ? | none | ? |
| 9.3.4--block_names_par · 2/2 | ? | ? | none | ? |
| 9.3.4--block_names_seq · 2/2 | ? | ? | none | ? |
| 9.3.5--statement_labels_par · 2/2 | ? | ? | none | ? |
| 9.3.5--statement_labels_seq · 2/2 | ? | ? | none | ? |
| illegal_block_label · 3/3 | ? | ? | `[ERR:CP5924] 20:24: Illegal block name with statement label: lbl.` • `[ERR:CP5924] 22:25: Illegal block name with statement label: other.` • `[ERR:CP5924] 28:24: Illegal block name with statement label: fk.` | ? |
| 9.4.1--delay_control · 2/2 | ? | ? | none | ? |
| 9.4.1--delay_control-sim · 2/2 | ? | ? | none | ? |
| 9.4.1--delay_control-two-blocks-sim · 3/3 | ? | ? | none | ? |
| 9.4.2--event_control_edge · 6/7, 1 skipped | ? | ? | none | ? |
| 9.4.2--event_control_negedge · 6/7, 1 skipped | ? | ? | none | ? |
| 9.4.2--event_control_posedge · 6/7, 1 skipped | ? | ? | none | ? |
| 9.4.2--event_control_sim · 6/7, 1 skipped | ? | ? | none | ? |
| 9.4.2--event_control_sim_minimal · 5/6, 1 skipped | ? | ? | none | ? |
| 9.4.2.1--event_comma_op · 6/6 | ? | ? | none | ? |
| 9.4.2.1--event_or_op · 6/6 | ? | ? | none | ? |
| 9.4.2.2--event_implicit · 5/5 | ? | ? | none | ? |
| 9.4.2.3--event_conditional · 5/5 | ? | ? | none | ? |
| 9.4.2.4--event_sequence · 5/5 | ? | ? | `[ERR:DL2507] 30:10: Illegal lhs of type wire "y".` • `[ERR:DL2516] 30:10: Model property "Assignment/vpiLhs" has an invalid value of type "RefObj".` • `[ERR:DL2507] 34:5: Illegal lhs of type wire "a".` • `[ERR:DL2516] 34:5: Model property "Assignment/vpiLhs" has an invalid value of type "RefObj".` • `[ERR:DL2507] 35:9: Illegal lhs of type wire "clk".` • `[ERR:DL2516] 35:9: Model property "Assignment/vpiLhs" has an invalid value of type "RefObj".` • `[ERR:DL2507] 36:9: Illegal lhs of type wire "clk".` • `[ERR:DL2516] 36:9: Model property "Assignment/vpiLhs" has an invalid value of type "RefObj".` • `[ERR:DL2507] 37:5: Illegal lhs of type wire "b".` • `[ERR:DL2516] 37:5: Model property "Assignment/vpiLhs" has an invalid value of type "RefObj".` • `[ERR:DL2507] 38:9: Illegal lhs of type wire "clk".` • `[ERR:DL2516] 38:9: Model property "Assignment/vpiLhs" has an invalid value of type "RefObj".` • `[ERR:DL2507] 39:9: Illegal lhs of type wire "clk".` • `[ERR:DL2516] 39:9: Model property "Assignment/vpiLhs" has an invalid value of type "RefObj".` • `[ERR:DL2507] 40:5: Illegal lhs of type wire "c".` • `[ERR:DL2516] 40:5: Model property "Assignment/vpiLhs" has an invalid value of type "RefObj".` • `[ERR:DL2507] 41:9: Illegal lhs of type wire "clk".` • `[ERR:DL2516] 41:9: Model property "Assignment/vpiLhs" has an invalid value of type "RefObj".` • `[ERR:DL2507] 42:9: Illegal lhs of type wire "clk".` • `[ERR:DL2516] 42:9: Model property "Assignment/vpiLhs" has an invalid value of type "RefObj".` | ? |
| 9.4.3--event_sequence_controls · 5/5 | ? | ? | none | ? |
| 9.4.5--event_blocking_assignment_delay · 3/3 | ? | ? | none | ? |
| 9.4.5--event_nonblocking_assignment_delay · 3/3 | ? | ? | none | ? |
| 9.4.5--event_nonblocking_assignment_event · 3/3 | ? | ? | none | ? |
| 9.4.5--event_nonblocking_assignment_repeat · 3/3 | ? | ? | none | ? |
| 9.4.5--event_nonblocking_assignment_repeat_int · 3/3 | ? | ? | none | ? |
| 9.4.5--event_nonblocking_assignment_repeat_int_neg · 3/3 | ? | ? | none | ? |
| 9.4.5--event_nonblocking_assignment_repeat_neg · 3/3 | ? | ? | none | ? |
| 9.6.1--wait_fork · 21/21 | ? | ? | none | ? |
| 9.6.2--disable · 17/17 | ? | ? | none | ? |
| 9.6.2--disable_other · 22/22 | ? | ? | none | ? |
| 9.6.3--disable_fork · 20/20 | ? | ? | none | ? |
| 9.7--process_cls_await · 26/26 | ? | ? | none | ? |
| 9.7--process_cls_kill · 4/5, 1 skipped | ? | ? | `[WRN:DV8514] 23:15: Failed to bind "process".` • `[WRN:DV8514] 23:24: Failed to bind "self".` • `[WRN:DV8514] 31:10: Failed to bind "await".` • `[WRN:DV8514] 34:14: Failed to bind "status".` • `[WRN:DV8514] 34:24: Failed to bind "process".` • `[WRN:DV8514] 34:33: Failed to bind "FINISHED".` • `[WRN:DV8514] 35:12: Failed to bind "kill".` • `[ERR:DV8504] 23:24: Null Actual: id:38, type:MethodFuncCall, name:self, relation:vpiPathElem.` • `[ERR:DV8504] 31:3: Null Actual: id:66, type:MethodTaskCall, name:await, relation:vpiStmt.` • `[ERR:DV8504] 34:7: Null Actual: id:74, type:SubroutineCall, name:status, relation:vpiOperand.` • `[ERR:DV8504] 35:5: Null Actual: id:84, type:MethodFuncCall, name:kill, relation:vpiStmt.` | ? |
| 9.7--process_cls_self · 5/5 | ? | ? | `[WRN:DV8514] 23:15: Failed to bind "process".` • `[WRN:DV8514] 23:24: Failed to bind "self".` • `[ERR:DV8504] 23:24: Null Actual: id:38, type:MethodFuncCall, name:self, relation:vpiPathElem.` | ? |
| 9.7--process_cls_suspend_resume · 4/5, 1 skipped | ? | ? | `[WRN:DV8514] 23:15: Failed to bind "process".` • `[WRN:DV8514] 23:24: Failed to bind "self".` • `[WRN:DV8514] 24:13: Failed to bind "suspend".` • `[WRN:DV8514] 33:11: Failed to bind "resume".` • `[WRN:DV8514] 35:10: Failed to bind "await".` • `[WRN:DV8514] 38:14: Failed to bind "status".` • `[WRN:DV8514] 38:24: Failed to bind "process".` • `[WRN:DV8514] 38:33: Failed to bind "FINISHED".` • `[WRN:DV8514] 39:12: Failed to bind "kill".` • `[ERR:DV8504] 23:24: Null Actual: id:38, type:MethodFuncCall, name:self, relation:vpiPathElem.` • `[ERR:DV8504] 24:6: Null Actual: id:45, type:MethodFuncCall, name:suspend, relation:vpiStmt.` • `[ERR:DV8504] 33:4: Null Actual: id:72, type:MethodFuncCall, name:resume, relation:vpiStmt.` • `[ERR:DV8504] 35:3: Null Actual: id:81, type:MethodTaskCall, name:await, relation:vpiStmt.` • `[ERR:DV8504] 38:7: Null Actual: id:89, type:SubroutineCall, name:status, relation:vpiOperand.` • `[ERR:DV8504] 39:5: Null Actual: id:99, type:MethodFuncCall, name:kill, relation:vpiStmt.` | ? |
