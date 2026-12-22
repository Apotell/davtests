| Program · cases | Asserts, in line with the LRM | Asserts against or differently from the LRM | HLC messages in the run log | Known issues |
|---|---|---|---|---|
| 7.2_structures_unpacked_basic · 12/13, 1 skipped | ? | ? | none | ? |
| illegal_struct_union_member · 10/10 | ? | ? | `[ERR:CP5894] 23:25: Illegal member type in v.` • `[ERR:CP5894] 26:32: Illegal member type in r.` • `[ERR:CP5894] 27:32: Illegal member type in u.` • `[ERR:CP5894] 28:34: Illegal member type in r.` • `[ERR:CP5894] 24:24: Illegal member type in v.` • `[ERR:CP5894] 29:36: Illegal member type in r.` • `[ERR:CP5894] 30:38: Illegal member type in r.` • `[ERR:CP5894] 31:23: Illegal member type in q.` • `[ERR:CP5894] 32:27: Illegal member type in h.` • `[ERR:CP5894] 33:26: Illegal member type in s.` | ? |
| packed_struct_rand_member · 1/1 | ? | ? | `[ERR:CP5895] 20:36: Illegal qualifier on a.` | ? |
| 7.2.1_structures_packed_basic · 13/14, 1 skipped | ? | ? | none | ? |
| 7.2.1_structures_packed_signed · 12/13, 1 skipped | ? | ? | none | ? |
| 7.2.1_structures_packed_unsigned · 12/13, 1 skipped | ? | ? | none | ? |
| 7.2.2_structures_packed_default-value · 11/11 | ? | ? | `[ERR:DL2505] 26:17: Illegal default value.` | ? |
| 7.2.2_structures_unpacked_default-value · 15/16, 1 skipped | ? | ? | none | ? |
| 7.3_unions_basic · 14/15, 1 skipped | ? | ? | none | ? |
| 7.3_unions_unpacked_basic · 13/14, 1 skipped | ? | ? | none | ? |
| 7.3.1_unions_packed_basic · 12/13, 1 skipped | ? | ? | none | ? |
| 7.3.2_unions_tagged_basic · 13/14, 1 skipped | ? | ? | none | ? |
| 7.3.2_unions_tagged_packed · 14/15, 1 skipped | ? | ? | none | ? |
| 7.4.1_arrays_packed_basic · 14/14 | ? | ? | none | ? |
| 7.4.2_arrays_unpacked_basic · 12/12 | ? | ? | none | ? |
| 7.4.4_memories_basic · 10/10 | ? | ? | none | ? |
| 7.4.4_memories_read-write · 14/14 | ? | ? | none | ? |
| 7.4.5_array_multidimensional_basic · 16/16 | ? | ? | none | ? |
| 7.4.5_array_multidimensional_copy · 15/16, 1 skipped | ? | ? | none | ? |
| 7.4.5_array_multidimensional_multi · 16/16 | ? | ? | none | ? |
| 7.4.5_array_multidimensional_subarrays · 17/18, 1 skipped | ? | ? | none | ? |
| 7.4.3_arrays_packed_equality · 14/14 | ? | ? | none | ? |
| 7.4.3_arrays_packed_onebit · 13/13 | ? | ? | none | ? |
| 7.4.3_arrays_packed_operations · 10/10 | ? | ? | none | ? |
| 7.4.3_arrays_packed_slice · 11/11 | ? | ? | none | ? |
| 7.4.3_arrays_packed_slice-equality · 10/10 | ? | ? | none | ? |
| 7.4.3_arrays_packed_treat-as-integer · 11/11 | ? | ? | none | ? |
| 7.4.3_arrays_packed_variable-slice · 12/12 | ? | ? | none | ? |
| 7.4.3_arrays_packed_variable-slice-zero · 11/12, 1 skipped | ? | ? | none | ? |
| 7.4.3_arrays_unpacked_equality · 14/14 | ? | ? | none | ? |
| 7.4.3_arrays_unpacked_onebit · 15/15 | ? | ? | none | ? |
| 7.4.3_arrays_unpacked_operations · 12/12 | ? | ? | none | ? |
| 7.4.3_arrays_unpacked_slice · 13/13 | ? | ? | none | ? |
| 7.4.3_arrays_unpacked_slice-equality · 12/12 | ? | ? | none | ? |
| 7.4.3_arrays_unpacked_variable-slice · 15/15 | ? | ? | none | ? |
| 7.5_array_dynamic_basic · 21/21 | ? | ? | none | ? |
| 7.5.1_array_dynamic_op-new · 32/32 | ? | ? | none | ? |
| illegal_new_target · 4/4 | ? | ? | `[ERR:CP5899] 28:5: Illegal target of new[]: fixed.` • `[ERR:CP5899] 29:5: Illegal target of new[]: q.` • `[ERR:CP5899] 30:5: Illegal target of new[]: assoc.` • `[ERR:CP5899] 31:5: Illegal target of new[]: scalar.` | ? |
| 7.5.2_array_dynamic_op-size · 32/32 | ? | ? | none | ? |
| 7.5.3_array_dynamic_op-delete · 39/39 | ? | ? | none | ? |
| 7.6_arrays_unpacked_assignments · 14/14 | ? | ? | none | ? |
| 7.7_arrays_unpacked_subroutines · 19/19 | ? | ? | none | ? |
| illegal_assoc_index_type · 5/5 | ? | ? | `[ERR:CP5901] 23:10: Illegal associative array index type: struct.` • `[ERR:CP5901] 24:10: Illegal associative array index type: real.` • `[ERR:CP5901] 25:10: Illegal associative array index type: shortreal.` • `[ERR:CP5901] 26:10: Illegal associative array index type: Rt.` • `[ERR:CP5901] 32:11: Illegal associative array index type: enum.` | ? |
| 7.8.1_array_associative_wildcard · 11/11 | ? | ? | none | ? |
| 7.8.2_array_associative_assoc_string · 10/10 | ? | ? | none | ? |
| 7.8.3_array_associative_class · 15/15 | ? | ? | none | ? |
| 7.8.4_array_associative_integral · 10/10 | ? | ? | none | ? |
| 7.8.5_array_associative_other · 15/15 | ? | ? | none | ? |
| 7.8.6_array_associative_nonexistent · 13/13 | ? | ? | none | ? |
| 7.8.7_array_associative_alloc · 17/17 | ? | ? | none | ? |
| 7.9.1_arrays_associative_methods_num · 14/14 | ? | ? | none | ? |
| 7.9.1_arrays_associative_methods_size · 14/14 | ? | ? | none | ? |
| 7.9.2_arrays_associative_methods_delete · 16/17, 1 skipped | ? | ? | none | ? |
| 7.9.3_arrays_associative_methods_exists · 12/12 | ? | ? | none | ? |
| 7.9.4_arrays_associative_methods_first · 11/12, 1 skipped | ? | ? | none | ? |
| 7.9.5_arrays_associative_methods_last · 11/12, 1 skipped | ? | ? | none | ? |
| 7.9.6_arrays_associative_methods_next · 9/10, 1 skipped | ? | ? | none | ? |
| 7.9.7_arrays_associative_methods_prev · 9/10, 1 skipped | ? | ? | none | ? |
| 7.9.8_arrays_associative_methods_traversal · 11/12, 1 skipped | ? | ? | none | ? |
| 7.9.9_array_associative_assignment · 17/17 | ? | ? | none | ? |
| 7.9.10_array_associative_arguments · 28/28 | ? | ? | none | ? |
| 7.9.11_array_associative_literals · 17/17 | ? | ? | none | ? |
| 7.10_queues_basic · 16/16 | ? | ? | none | ? |
| 7.10_queues_slice · 33/33 | ? | ? | none | ? |
| 7.10_queues_size · 15/15 | ? | ? | none | ? |
| 7.10_queues_insert · 18/18 | ? | ? | none | ? |
| 7.10_queues_delete · 26/26 | ? | ? | none | ? |
| 7.10_queues_pop_front · 24/24 | ? | ? | none | ? |
| 7.10_queues_pop_back · 24/24 | ? | ? | none | ? |
| 7.10_queues_push_front · 19/19 | ? | ? | none | ? |
| 7.10_queues_push_back · 19/19 | ? | ? | none | ? |
| 7.10_queues_persistence · 32/32 | ? | ? | none | ? |
| 7.10_queues_delete_assign · 28/28 | ? | ? | none | ? |
| 7.10_queues_insert_assign · 22/22 | ? | ? | none | ? |
| 7.10_queues_pop_back_assing · 24/24 | ? | ? | none | ? |
| 7.10_queues_pop_front_assign · 26/26 | ? | ? | none | ? |
| 7.10_queues_push_back_assign · 19/19 | ? | ? | none | ? |
| 7.10_queues_push_front_assign · 19/19 | ? | ? | none | ? |
| 7.10_queues_bounded · 27/27 | ? | ? | none | ? |
| 7.10_queues_max-size · 19/19 | ? | ? | none | ? |
| 7.11_dimensions · 13/13 | ? | ? | none | ? |
| 7.11_high · 13/13 | ? | ? | none | ? |
| 7.11_increment · 13/13 | ? | ? | none | ? |
| 7.11_left · 13/13 | ? | ? | none | ? |
| 7.11_low · 13/13 | ? | ? | none | ? |
| 7.11_right · 13/13 | ? | ? | none | ? |
| 7.11_size · 13/13 | ? | ? | none | ? |
| 7.11_unpacked-dimensions · 13/13 | ? | ? | none | ? |
| missing_with_clause · 5/5 | ? | ? | `[WRN:DV8514] 23:13: Failed to bind "find".` • `[WRN:DV8514] 23:18: Failed to bind "x".` • `[WRN:DV8514] 24:13: Failed to bind "find_index".` • `[WRN:DV8514] 25:11: Failed to bind "map".` • `[WRN:DV8514] 26:11: Failed to bind "sum".` • `[WRN:DV8514] 26:15: Failed to bind "z".` • `[WRN:DV8514] 27:13: Failed to bind "find".` • `[WRN:DV8514] 28:13: Failed to bind "find".` • `[WRN:DV8514] 29:11: Failed to bind "map".` • `[WRN:DV8514] 30:11: Failed to bind "sum".` • `[WRN:DV8514] 31:11: Failed to bind "sum".` • `[WRN:DV8514] 32:13: Failed to bind "unique".` • `[ERR:CP5904] 23:10: Missing with clause for find.` • `[ERR:DV8504] 23:10: Null Actual: id:42, type:MethodFuncCall, name:find, relation:vpiRhs.` • `[ERR:CP5828] 23:18: Undefined variable "x".` • `[ERR:CP5904] 24:10: Missing with clause for find_index.` • `[ERR:DV8504] 24:10: Null Actual: id:48, type:SubroutineCall, name:find_index, relation:vpiRhs.` • `[ERR:CP5904] 25:9: Missing with clause for map.` • `[ERR:DV8504] 25:9: Null Actual: id:54, type:MethodFuncCall, name:map, relation:vpiRhs.` • `[ERR:CP5904] 26:9: Missing with clause for sum.` • `[ERR:DV8504] 26:9: Null Actual: id:62, type:MethodFuncCall, name:sum, relation:vpiRhs.` • `[ERR:CP5828] 26:15: Undefined variable "z".` • `[ERR:DV8504] 27:10: Null Actual: id:71, type:MethodFuncCall, name:find, relation:vpiRhs.` • `[ERR:DV8504] 28:10: Null Actual: id:85, type:MethodFuncCall, name:find, relation:vpiRhs.` • `[ERR:DV8504] 29:9: Null Actual: id:99, type:MethodFuncCall, name:map, relation:vpiRhs.` • `[ERR:DV8504] 30:9: Null Actual: id:108, type:SubroutineCall, name:sum, relation:vpiRhs.` • `[ERR:DV8504] 31:9: Null Actual: id:119, type:MethodFuncCall, name:sum, relation:vpiRhs.` • `[ERR:DV8504] 32:10: Null Actual: id:126, type:MethodFuncCall, name:unique, relation:vpiRhs.` | ? |
| 7.12_arrays_associative_locator-methods_find · 24/24 | ? | ? | none | ? |
| 7.12_arrays_associative_locator-methods_find-first · 24/24 | ? | ? | none | ? |
| 7.12_arrays_associative_locator-methods_find-first-index · 24/24 | ? | ? | none | ? |
| 7.12_arrays_associative_locator-methods_find-index · 24/24 | ? | ? | none | ? |
| 7.12_arrays_associative_locator-methods_find-last · 24/24 | ? | ? | none | ? |
| 7.12_arrays_associative_locator-methods_find-last-index · 24/24 | ? | ? | none | ? |
| 7.12_arrays_associative_locator-methods_max · 24/24 | ? | ? | none | ? |
| 7.12_arrays_associative_locator-methods_min · 24/24 | ? | ? | none | ? |
| 7.12_arrays_associative_locator-methods_unique · 25/25 | ? | ? | none | ? |
| 7.12_arrays_associative_locator-methods_unique-index · 25/25 | ? | ? | none | ? |
| 7.12.2_arrays_unpacked_reverse · 13/14, 1 skipped | ? | ? | none | ? |
| 7.12.2_arrays_unpacked_rsort · 13/14, 1 skipped | ? | ? | none | ? |
| 7.12.2_arrays_unpacked_shuffle · 13/14, 1 skipped | ? | ? | none | ? |
| 7.12.2_arrays_unpacked_sort · 13/14, 1 skipped | ? | ? | none | ? |
| 7.12.3_arrays_unpacked_and · 14/15, 1 skipped | ? | ? | none | ? |
| 7.12.3_arrays_unpacked_or · 14/15, 1 skipped | ? | ? | none | ? |
| 7.12.3_arrays_unpacked_product · 14/15, 1 skipped | ? | ? | none | ? |
| 7.12.3_arrays_unpacked_sum · 14/15, 1 skipped | ? | ? | none | ? |
| 7.12.3_arrays_unpacked_xor · 14/15, 1 skipped | ? | ? | none | ? |
| 7.12.4_arrays_unpacked_index · 16/17, 1 skipped | ? | ? | `[WRN:DV8514] 22:35: Failed to bind "index".` | ? |
