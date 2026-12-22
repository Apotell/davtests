| Program · cases | Asserts, in line with the LRM | Asserts against or differently from the LRM | HLC messages in the run log | Known issues |
|---|---|---|---|---|
| 6.5--variable_assignment · 10/10 | ? | ? | none | ? |
| 6.5--variable_mixed_assignments · 22/22 | ? | ? | `[ERR:CP5920] 22:24: Variable assigned by more than one process: v,` | ? |
| 6.5--variable_multiple_assignments · 10/10 | ? | ? | `[ERR:DL2506] 20:9: Multiple continuous assignments to: v.` | ? |
| 6.5--variable_redeclare · 9/9 | ? | ? | `[ERR:CP5941] 19:7: Duplicate v,` | ? |
| 6.6.7--nettype · 9/9 | ? | ? | none | ? |
| 6.6.7--nettype_resolution_fn · 24/24 | ? | ? | none | ? |
| 6.6.8--ic_decl_dimensions · 7/7 | ? | ? | none | ? |
| 6.6.8--ic_decl_forms · 8/8 | ? | ? | none | ? |
| 6.6.8--ic_err_continuous_assign · 6/6 | ? | ? | `[NTE:CP5810] 31:24: Implicit port type (wire) for "p".` • `[ERR:CP5865] 36:10: Illegal use of interconnect net y.` • `[ERR:CP5865] 50:17: Illegal use of interconnect net w4.` • `[ERR:CP5865] 44:10: Illegal use of interconnect net w1.` • `[ERR:CP5865] 46:14: Illegal use of interconnect net w2.` • `[ERR:CP5865] 48:10: Illegal use of interconnect net w3.` • `[ERR:CP5865] 48:15: Illegal use of interconnect net w4.` | ? |
| 6.6.8--ic_err_expressions · 6/6 | ? | ? | `[ERR:CP5931] 51:14: Illegal alias statement: b.` • `[ERR:CP5865] 43:16: Illegal use of interconnect net w1.` • `[ERR:CP5865] 45:15: Illegal use of interconnect net w2.` • `[ERR:CP5865] 47:16: Illegal use of interconnect net w3.` • `[ERR:CP5865] 49:19: Illegal use of interconnect net w4.` | ? |
| 6.6.8--ic_err_procedural · 6/6 | ? | ? | `[NTE:CP5810] 31:24: Implicit port type (wire) for "p".` • `[ERR:CP5865] 43:20: Illegal use of interconnect net w1.` • `[ERR:CP5865] 45:12: Illegal use of interconnect net w2.` • `[ERR:CP5865] 47:15: Illegal use of interconnect net w3.` • `[ERR:CP5865] 49:20: Illegal use of interconnect net w4.` • `[ERR:CP5865] 51:18: Illegal use of interconnect net w5.` | ? |
| 6.6.8--ic_err_syntax_data_type · 1/1 | ? | ? | `[SNT:PA5508] 29:15: Syntax error: mismatched input 'logic' expecting {POUND_POUND_DELAY, POUND_ONESTEP, POUND_DELAY, '#', 'this', 'randomize', 'sample', ESCAPED_IDENTIFIER, SIMPLE_IDENTIFIER},` | ? |
| 6.6.8--ic_err_syntax_decl_assignment · 1/1 | ? | ? | `[SNT:PA5508] 29:17: Syntax error: mismatched input '=' expecting {',', ';', '['},` | ? |
| 6.6.8--ic_err_syntax_int_port · 2/2 | ? | ? | `[SNT:PA5509] 28:28: Reserved keyword: int.` | ? |
| 6.6.8--ic_err_syntax_strength · 1/1 | ? | ? | `[SNT:PA5508] 29:15: Syntax error: mismatched input '(' expecting {POUND_POUND_DELAY, POUND_ONESTEP, POUND_DELAY, '#', 'this', 'randomize', 'sample', ESCAPED_IDENTIFIER, SIMPLE_IDENTIFIER},` | ? |
| 6.6.8--ic_err_syntax_three_delays · 1/1 | ? | ? | `[SNT:PA5508] 29:16: Syntax error: no viable alternative at input '#(',` • `[ERR:DV8512] 1:1: Found 1 orphan node(s).` • `[ERR:DV8513] Found 2 weak node(s).` | ? |
| 6.6.8--ic_err_syntax_three_names · 1/1 | ? | ? | `[SNT:PA5508] 32:19: Syntax error: mismatched input ',' expecting {';', '['},` • `[NTE:CP5810] 28:24: Implicit port type (wire) for "p".` • `[WRN:DV8514] 35:11: Failed to bind "c".` | ? |
| 6.6.8--ic_lrm_mixed_nettypes · 6/6 | ? | ? | none | ? |
| 6.6.8--ic_net_alias · 7/7 | ? | ? | `[NTE:CP5810] 30:25: Implicit port type (wire) for "p".` • `[NTE:CP5810] 33:31: Implicit port type (wire) for "p".` | ? |
| 6.6.8--ic_scopes · 7/7 | ? | ? | `[NTE:CP5810] 30:24: Implicit port type (wire) for "p".` | ? |
| 6.6.8--ic_selects_in_connections · 8/8 | ? | ? | `[NTE:CP5810] 30:25: Implicit port type (wire) for "p".` • `[NTE:CP5810] 33:31: Implicit port type (wire) for "p".` • `[NTE:CP5810] 36:31: Implicit port type (wire) for "p".` | ? |
| 6.6.8--ic_user_nettype · 6/6 | ? | ? | `[NTE:CP5810] 52:25: Implicit port type (wire) for "o".` | ? |
| 6.6.8--ic_wire_side_assignments · 6/6 | ? | ? | `[NTE:CP5810] 30:24: Implicit port type (wire) for "o".` | ? |
| 6.6.8--interconnect · 20/21, 1 skipped | ? | ? | `[NTE:CP5810] 26:21: Implicit port type (wire) for "out".` | ? |
| 6.9.1--logic_vector · 11/11 | ? | ? | none | ? |
| 6.9.2--vector_scalared · 16/16 | ? | ? | none | ? |
| 6.9.2--vector_vectored · 43/43 | ? | ? | none | ? |
| 6.9.2--vector_vectored_inv · 1/1 | ? | ? | `[SNT:PA5520] 17:7: Keyword "vectored" is only allowed in a net declaration.` • `[SNT:PA5508] 17:23: Syntax error: missing ';' at 'a',` • `[WRN:DV8514] 19:9: Failed to bind "a".` • `[ERR:CP5828] 19:9: Undefined variable "a".` | ? |
| 6.10--implicit_continuous_assignment · 19/19 | ? | ? | none | ? |
| 6.10--implicit_port · 23/23 | ? | ? | none | ? |
| 6.10--implicit_port_connection · 23/23 | ? | ? | `[NTE:CP5810] 25:38: Implicit port type (wire) for "c".` • `[WRN:DV8514] 20:17: Failed to bind "c".` • `[WRN:DV8514] 22:13: Failed to bind "c".` | ? |
| 6.12--real · 8/8 | ? | ? | none | ? |
| 6.12--real_bit_select · 12/13, 1 skipped | ? | ? | none | ? |
| 6.12--real_bit_select_idx · 16/16 | ? | ? | `[ERR:DL2503] 22:15: Can't use a real type as bit select "a".` • `[ERR:CP5873] 22:13: Illegal real index in select expression: a.` | ? |
| 6.12--real_edge · 13/13 | ? | ? | `[ERR:CP5872] 19:11: Illegal edge event control on real variable a.` | ? |
| 6.12--realtime · 9/9 | ? | ? | none | ? |
| 6.12--shortreal · 10/10 | ? | ? | none | ? |
| 6.13--void · 10/10 | ? | ? | none | ? |
| 6.14--chandle · 9/9 | ? | ? | none | ? |
| 6.16--string · 6/6 | ? | ? | none | ? |
| 6.16.1--string_len · 13/13 | ? | ? | none | ? |
| 6.16.2--string_putc · 12/12 | ? | ? | none | ? |
| 6.16.3--string_getc · 14/14 | ? | ? | none | ? |
| 6.16.4--string_toupper · 13/13 | ? | ? | none | ? |
| 6.16.5--string_tolower · 13/13 | ? | ? | none | ? |
| 6.16.6--string_compare · 15/15 | ? | ? | none | ? |
| 6.16.7--string_icompare · 12/12 | ? | ? | none | ? |
| 6.16.8--string_substr · 15/15 | ? | ? | none | ? |
| 6.16.9--string_atobin · 13/13 | ? | ? | none | ? |
| 6.16.9--string_atohex · 12/12 | ? | ? | none | ? |
| 6.16.9--string_atoi · 11/11 | ? | ? | none | ? |
| 6.16.9--string_atooct · 11/11 | ? | ? | none | ? |
| 6.16.10--string_atoreal · 11/11 | ? | ? | none | ? |
| 6.16.11--string_itoa · 11/11 | ? | ? | none | ? |
| 6.16.12--string_hextoa · 11/11 | ? | ? | none | ? |
| 6.16.13--string_octtoa · 11/11 | ? | ? | none | ? |
| 6.16.14--string_bintoa · 11/11 | ? | ? | none | ? |
| 6.16.15--string_realtoa · 10/10 | ? | ? | none | ? |
| 6.17--event · 6/6 | ? | ? | none | ? |
| 6.18--typedef · 9/9 | ? | ? | none | ? |
| 6.19--enum_anon · 10/11, 1 failed | ? | ? | none | ? |
| 6.19--enum_value_inv · 10/10 | ? | ? | `[ERR:DL2509] 24:4: Enum const size does not match base type size "Global".` • `[ERR:DL2509] 25:4: Enum const size does not match base type size "Local".` | ? |
| 6.19--enum_xx · 10/10 | ? | ? | none | ? |
| 6.19--enum_xx_inv · 10/10 | ? | ? | `[ERR:CP5879] 18:23: Illegal x or z value in enum b.` | ? |
| 6.19--enum_xx_inv_order · 10/10 | ? | ? | `[ERR:CP5879] 18:35: Illegal x or z value in enum c.` | ? |
| 6.19.1--enum_typedef · 11/11 | ? | ? | none | ? |
| 6.19.2--enum_sequence · 10/10 | ? | ? | none | ? |
| 6.19.2--enum_sequence_range · 10/10 | ? | ? | none | ? |
| 6.19.3--enum_type_checking · 10/10 | ? | ? | none | ? |
| 6.19.3--enum_type_checking_inv · 6/6 | ? | ? | `[ERR:CP5831] 22:3: Incompatible types: "val" is assigned "1".` | ? |
| 6.19.4--enum_numerical_expr · 12/12 | ? | ? | none | ? |
| 6.19.4--enum_numerical_expr_cast · 10/10 | ? | ? | none | ? |
| 6.19.4--enum_numerical_expr_no_cast · 10/10 | ? | ? | `[ERR:CP5831] 23:3: Incompatible types: "val" is assigned "1".` | ? |
| 6.19.5.1--enum_first · 9/9 | ? | ? | `[ERR:CP5887] 19:5: Explicit static or automatic required for val.` | ? |
| 6.19.5.2--enum_last · 9/9 | ? | ? | `[ERR:CP5887] 19:5: Explicit static or automatic required for val.` | ? |
| 6.19.5.3--enum_next · 9/9 | ? | ? | `[ERR:CP5887] 19:5: Explicit static or automatic required for val.` | ? |
| 6.19.5.4--enum_prev · 9/9 | ? | ? | `[ERR:CP5887] 19:5: Explicit static or automatic required for val.` | ? |
| 6.19.5.5--enum_num · 11/11 | ? | ? | `[ERR:CP5887] 19:5: Explicit static or automatic required for val.` • `[ERR:CP5887] 20:7: Explicit static or automatic required for n.` | ? |
| 6.19.5.6--enum_name · 11/11 | ? | ? | `[ERR:CP5887] 19:5: Explicit static or automatic required for val.` • `[ERR:CP5887] 20:10: Explicit static or automatic required for s.` | ? |
| 6.20.2--parameter · 9/9 | ? | ? | none | ? |
| 6.20.2--parameter_aggregate · 22/22 | ? | ? | none | ? |
| 6.20.2--parameter_dep · 44/44 | ? | ? | none | ? |
| 6.20.2--parameter_port_list · 7/7 | ? | ? | none | ? |
| 6.20.2--parameter_range · 8/8 | ? | ? | none | ? |
| 6.20.2--parameter_real · 7/7 | ? | ? | none | ? |
| 6.20.2.1--parameter_unbounded · 38/38 | ? | ? | none | ? |
| 6.20.3--parameter_type · 14/14 | ? | ? | none | ? |
| 6.20.4--localparam · 8/8 | ? | ? | none | ? |
| 6.20.4--localparam_int · 10/10 | ? | ? | none | ? |
| 6.20.4--localparam_logic · 17/17 | ? | ? | none | ? |
| 6.20.4--localparam_string · 13/13 | ? | ? | none | ? |
| 6.20.4--localparam_unsigned_int · 11/11 | ? | ? | none | ? |
| 6.20.5--specparam · 8/8 | ? | ? | none | ? |
| 6.20.5--specparam_inv · 15/15 | ? | ? | `[WRN:DV8514] 19:16: Failed to bind "delay".` • `[ERR:CP5882] 19:16: Illegal use of specparam delay.` | ? |
| 6.20.6--const · 19/19 | ? | ? | none | ? |
| 6.23--type_op · 25/25 | ? | ? | none | ? |
| 6.23--type_op_compare · 8/8 | ? | ? | none | ? |
| 6.24.1--cast_op · 12/12 | ? | ? | none | ? |
| 6.24.2--cast_fn · 14/14 | ? | ? | none | ? |
| 6.24.2--cast_task · 10/10 | ? | ? | none | ? |
| 6.24.3--bitstream_cast · 15/15 | ? | ? | none | ? |
| illegal_declaration_location · 3/3 | ? | ? | `[ERR:CP5869] 20:17: Illegal automatic lifetime outside a procedural context: pa.` • `[ERR:CP5869] 24:19: Illegal automatic lifetime outside a procedural context: ia.` • `[ERR:CP5869] 27:17: Illegal automatic lifetime outside a procedural context: a.` | ? |
| illegal_hier_type_reference · 2/2 | ? | ? | `[ERR:CP5876] 29:11: Illegal hierarchical reference to type i.T.` • `[ERR:CP5876] 30:11: Illegal hierarchical reference to type m.U.` | ? |
| illegal_net_declarations · 4/4 | ? | ? | `[ERR:CP5859] 22:16: Charge strength requires a trireg net: w_charge.` • `[ERR:CP5858] 24:25: Drive strength requires a net assignment: w_drive.` • `[ERR:CP5866] 26:17: Vectored/scalared net requires a packed dimension: v_scalar.` • `[ERR:CP5866] 27:17: Vectored/scalared net requires a packed dimension: s_scalar.` | ? |
| illegal_reg_after_net_type · 2/2 | ? | ? | `[ERR:CP5868] 20:8: Illegal reg keyword after net type: r.` • `[ERR:CP5868] 21:7: Illegal reg keyword after net type: t.` | ? |
| localparam_no_value · 3/3 | ? | ? | `[ERR:CP5880] 20:18: Localparam requires a value: L.` • `[ERR:CP5880] 22:19: Localparam requires a value: LT.` • `[ERR:CP5880] 23:17: Localparam requires a value: body_p.` | ? |
| missing_lifetime_keyword · 3/3 | ? | ? | `[ERR:CP5887] 38:9: Explicit static or automatic required for svar2.` • `[ERR:CP5887] 40:11: Explicit static or automatic required for loop3.` • `[ERR:CP5887] 45:9: Explicit static or automatic required for y.` | ? |
| missing_var_keyword · 2/2 | ? | ? | `[ERR:CP5890] 21:3: Type reference declaration requires a var or net type keyword: b.` • `[ERR:CP5890] 25:5: Type reference declaration requires a var or net type keyword: e.` | ? |
| uwire_on_pass_switch · 2/2 | ? | ? | `[ERR:CP5862] 24:12: Illegal uwire on bidirectional pass switch terminal: u1.` • `[ERR:CP5862] 26:20: Illegal uwire on bidirectional pass switch terminal: ub.` | ? |
