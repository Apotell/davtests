| Program · cases | Asserts, in line with the LRM | Asserts against or differently from the LRM | HLC messages in the run log | Known issues |
|---|---|---|---|---|
| 11.3.5--expr_short_circuit · 10/11, 1 skipped | ? | ? | none | ? |
| 11.3.6--assign_in_exp · 7/7 | ? | ? | none | ? |
| 11.3.6--assign_in_exp-sim · 9/10, 1 skipped | ? | ? | none | ? |
| 11.3.6--assign_in_expr · 7/7 | ? | ? | none | ? |
| 11.3.6--assign_in_expr-sim · 8/9, 1 skipped | ? | ? | none | ? |
| 11.3.6--assign_in_expr_inv · 1/1 | ? | ? | `[SNT:PA5508] 23:7: Syntax error: mismatched input '=' expecting ';',` | ? |
| 11.3.6--assign_in_expression · 6/6 | ? | ? | none | ? |
| 11.3.6--assign_in_expression-sim · 9/10, 1 skipped | ? | ? | none | ? |
| 11.3.6--assignment_in_expression · 7/7 | ? | ? | none | ? |
| 11.3.6--assignment_in_expression-sim · 9/10, 1 skipped | ? | ? | none | ? |
| 11.3.6--two_assign_in_expr · 8/8 | ? | ? | none | ? |
| 11.3.6--two_assign_in_expr-sim · 10/11, 1 skipped | ? | ? | none | ? |
| 11.4.1--assignment-sim · 11/12, 1 skipped | ? | ? | none | ? |
| 11.4.2--unary_op_dec · 8/8 | ? | ? | none | ? |
| 11.4.2--unary_op_dec-sim · 8/9, 1 skipped | ? | ? | none | ? |
| 11.4.2--unary_op_inc · 8/8 | ? | ? | none | ? |
| 11.4.2--unary_op_inc-sim · 8/9, 1 skipped | ? | ? | none | ? |
| 11.4.5--equality-op · 10/11, 1 skipped | ? | ? | none | ? |
| 11.4.10--arith-shift-assignment-signed · 11/12, 1 skipped | ? | ? | `[WRN:DL2514] 27:39: Critical: Signed vs Unsigned port connection "b".` • `[WRN:DL2514] 28:39: Critical: Signed vs Unsigned port connection "c".` | ? |
| 11.4.10--arith-shift-assignment-unsigned · 11/12, 1 skipped | ? | ? | none | ? |
| 11.4.10--arith-shift-signed · 11/12, 1 skipped | ? | ? | `[WRN:DL2514] 25:39: Critical: Signed vs Unsigned port connection "b".` • `[WRN:DL2514] 26:39: Critical: Signed vs Unsigned port connection "c".` | ? |
| 11.4.10--arith-shift-unsigned · 11/12, 1 skipped | ? | ? | none | ? |
| 11.4.11--cond_op · 6/6 | ? | ? | none | ? |
| 11.4.11--cond_op-sim · 7/8, 1 skipped | ? | ? | none | ? |
| 11.4.11_simple_cond_op-sim · 8/8 | ? | ? | `[NTE:CP5810] 16:28: Implicit port type (wire) for "b".` | ? |
| 11.4.12--concat_op · 8/8 | ? | ? | none | ? |
| 11.4.12--concat_op-sim · 9/10, 1 skipped | ? | ? | none | ? |
| 11.4.12_simple_concat_op-sim · 7/7 | ? | ? | `[NTE:CP5810] 16:55: Implicit port type (wire) for "c".` | ? |
| 11.4.12.1--nested_repl_op · 9/9 | ? | ? | none | ? |
| 11.4.12.1--nested_repl_op-sim · 9/10, 1 skipped | ? | ? | none | ? |
| 11.4.12.1--repl_op · 9/9 | ? | ? | none | ? |
| 11.4.12.1--repl_op-sim · 10/11, 1 skipped | ? | ? | none | ? |
| 11.4.12.1_simple_repl_op-sim · 7/7 | ? | ? | `[NTE:CP5810] 16:41: Implicit port type (wire) for "b".` | ? |
| illegal_replication_count · 3/3 | ? | ? | `[ERR:CP5932] 22:15: Illegal replication multiplier: 1'bz.` • `[ERR:CP5932] 23:15: Illegal replication multiplier: 1'bx.` • `[ERR:CP5932] 24:15: Illegal replication multiplier: -1.` | ? |
| 11.4.12.2--string_concat_op · 9/10, 1 skipped | ? | ? | none | ? |
| 11.4.12.2--string_repl_op · 9/10, 1 skipped | ? | ? | none | ? |
| 11.4.13--set_member · 8/8 | ? | ? | none | ? |
| 11.4.13--set_member-sim · 6/7, 1 skipped | ? | ? | none | ? |
| 11.4.13_simple_set_member-sim · 9/9 | ? | ? | `[NTE:CP5810] 16:34: Implicit port type (wire) for "b".` | ? |
| 11.4.14.1--stream_concat · 9/10, 1 skipped | ? | ? | none | ? |
| 11.4.14.1--stream_concat-sim · 7/8, 1 skipped | ? | ? | none | ? |
| 11.4.14.2--reorder_stream · 7/8, 1 skipped | ? | ? | none | ? |
| 11.4.14.2--reorder_stream-sim · 7/8, 1 skipped | ? | ? | none | ? |
| 11.4.14.2--reorder_stream_byte · 8/9, 1 skipped | ? | ? | none | ? |
| 11.4.14.2--reorder_stream_byte-sim · 8/9, 1 skipped | ? | ? | none | ? |
| 11.4.14.3--unpack_stream · 7/7 | ? | ? | `[ERR:CP5887] 22:13: Explicit static or automatic required for d.` | ? |
| 11.4.14.3--unpack_stream-sim · 9/9 | ? | ? | `[ERR:CP5887] 23:13: Explicit static or automatic required for d.` | ? |
| 11.4.14.3--unpack_stream_inv · 6/7, 1 skipped | ? | ? | `[ERR:CP5887] 24:6: Explicit static or automatic required for d.` | ? |
| 11.4.14.3--unpack_stream_pad · 7/7 | ? | ? | `[ERR:CP5887] 22:14: Explicit static or automatic required for d.` | ? |
| 11.4.14.3--unpack_stream_pad-sim · 8/8 | ? | ? | `[ERR:CP5887] 23:14: Explicit static or automatic required for d.` | ? |
| 11.4.14.3_simple_unpack_stream-sim · 7/7 | ? | ? | `[NTE:CP5810] 16:70: Implicit port type (wire) for "d".` | ? |
| 11.4.14.4--dynamic_array_stream · 11/11 | ? | ? | none | ? |
| 11.4.14.4--dynamic_array_stream-sim · 12/13, 1 skipped | ? | ? | none | ? |
| 11.4.14.4--dynamic_array_stream_with · 8/8 | ? | ? | none | ? |
| 11.5.1--idx_neg_part_select · 7/7 | ? | ? | none | ? |
| 11.5.1--idx_neg_part_select-sim · 7/8, 1 skipped | ? | ? | none | ? |
| 11.5.1--idx_pos_part_select · 7/7 | ? | ? | none | ? |
| 11.5.1--idx_pos_part_select-sim · 7/8, 1 skipped | ? | ? | none | ? |
| 11.5.1--idx_select · 7/7 | ? | ? | none | ? |
| 11.5.1--idx_select-sim · 7/8, 1 skipped | ? | ? | none | ? |
| 11.5.1--non_idx_part_select · 7/7 | ? | ? | none | ? |
| 11.5.1--non_idx_part_select-sim · 7/8, 1 skipped | ? | ? | none | ? |
| 11.5.1_simple_idx_neg_part_select-sim · 7/7 | ? | ? | `[NTE:CP5810] 16:41: Implicit port type (wire) for "b".` | ? |
| 11.5.1_simple_idx_pos_part_select-sim · 7/7 | ? | ? | `[NTE:CP5810] 16:41: Implicit port type (wire) for "b".` | ? |
| 11.5.1_simple_idx_select-sim · 7/7 | ? | ? | `[NTE:CP5810] 16:34: Implicit port type (wire) for "b".` | ? |
| 11.5.1_simple_non_idx_part_select-sim · 7/7 | ? | ? | `[NTE:CP5810] 16:40: Implicit port type (wire) for "b".` | ? |
| illegal_range · 4/4 | ? | ? | `[ERR:CP5934] 23:14: Illegal range: a[i+:0].` • `[ERR:CP5934] 24:14: Illegal range: a[i-:-2].` • `[ERR:CP5934] 25:14: Illegal range: a[i+:4'd0].` • `[ERR:CP5934] 26:14: Illegal range: a[i+:1'bx].` | ? |
| 11.5.2--array_addressing · 6/6 | ? | ? | none | ? |
| 11.5.2--array_addressing-sim · 8/9, 1 skipped | ? | ? | none | ? |
| 11.5.2--multi_dim_array_addressing · 6/6 | ? | ? | none | ? |
| 11.5.2--multi_dim_array_addressing-sim · 8/9, 1 skipped | ? | ? | none | ? |
| 11.5.2_simple_array_addressing-sim · 8/8 | ? | ? | `[NTE:CP5810] 16:40: Implicit port type (wire) for "b".` | ? |
| 11.7--signed_func · 7/7 | ? | ? | none | ? |
| 11.7--signed_func-sim · 7/8, 1 skipped | ? | ? | `[WRN:DL2514] 22:37: Critical: Signed vs Unsigned port connection "a".` | ? |
| 11.7--unsigned_func · 7/7 | ? | ? | none | ? |
| 11.7--unsigned_func-sim · 7/8, 1 skipped | ? | ? | none | ? |
| 11.9--tagged_union · 9/9 | ? | ? | none | ? |
| 11.9--tagged_union_member_access · 7/7 | ? | ? | none | ? |
| 11.9--tagged_union_member_access-sim · 8/9, 1 skipped | ? | ? | none | ? |
| 11.9--tagged_union_member_access_inv · 7/8, 1 skipped | ? | ? | none | ? |
| 11.10--string_bit_array · 7/8, 1 skipped | ? | ? | none | ? |
| 11.10--string_bit_array-sim · 7/8, 1 skipped | ? | ? | none | ? |
| 11.10.1--string_compare · 6/7, 1 skipped | ? | ? | none | ? |
| 11.10.1--string_concat · 8/9, 1 skipped | ? | ? | none | ? |
| 11.10.1--string_copy · 7/8, 1 skipped | ? | ? | none | ? |
| 11.10.3--empty_string · 6/7, 1 skipped | ? | ? | none | ? |
| 11.10.3--empty_string-sim · 6/7, 1 skipped | ? | ? | none | ? |
| 11.11--min_max_avg_delay · 7/7 | ? | ? | none | ? |
| 11.12--let_construct · 9/10, 1 skipped | ? | ? | none | ? |
