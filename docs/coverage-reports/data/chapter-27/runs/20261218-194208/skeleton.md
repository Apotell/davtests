| Program · cases | Asserts, in line with the LRM | Asserts against or differently from the LRM | HLC messages in the run log | Known issues |
|---|---|---|---|---|
| 27.2--gen_block_decl_items · 9/10, 1 failed | ? | ? | `[ERR:DL2516] 33:5: Model property "GenBlock/vpiStmt" has an invalid value of type "CoverGroup".` • `[ERR:DL2516] 36:5: Model property "GenBlock/vpiStmt" has an invalid value of type "PropertyDecl".` • `[ERR:DL2516] 50:5: Model property "GenBlock/vpiStmt" has an invalid value of type "LetDecl".` | ? |
| 27.2--gen_block_items · 10/10 | ? | ? | none | ? |
| 27.2--gen_block_param_localparam · 9/9 | ? | ? | none | ? |
| 27.2--gen_block_port_decl_err · 2/2 | ? | ? | `[SNT:PA5508] 26:4: Syntax error: extraneous input 'input' expecting {';', 'default', 'extern', 'interface', 'virtual', 'class', 'checker', 'type', 'clocking', 'defparam', 'bind', 'const', 'function', 'static', 'rand', 'constraint', 'if', 'automatic', 'localparam', 'parameter', 'import', 'genvar', 'typedef', 'enum', 'struct', 'union', 'string', 'chandle', 'event', '[', 'byte', 'shortint', 'int', 'longint', 'integer', 'time', 'bit', 'logic', 'reg', 'shortreal', 'real', 'realtime', 'supply0', 'supply1', 'tri', 'triand', 'trior', 'tri0', 'tri1', 'wire', 'uwire', 'wand', 'wor', 'trireg', 'signed', 'unsigned', 'interconnect', 'var', '$', 'export', 'modport', DOLLAR_UNIT, '(*', 'assert', 'property', 'assume', 'cover', 'not', 'or', 'and', 'sequence', 'covergroup', 'begin', 'end', 'pulldown', 'pullup', 'cmos', 'rcmos', 'bufif0', 'bufif1', 'notif0', 'notif1', 'nmos', 'pmos', 'rnmos', 'rpmos', 'nand', 'nor', 'xor', 'xnor', 'buf', 'tranif0', 'tranif1', 'rtranif1', 'rtranif0', 'tran', 'rtran', 'generate', 'case', 'for', 'global', 'initial', 'assign', 'alias', 'always', 'always_comb', 'always_latch', 'always_ff', 'restrict', 'let', 'this', DOLLAR_ROOT, 'randomize', 'final', 'task', 'sample', 'nettype', ESCAPED_IDENTIFIER, SIMPLE_IDENTIFIER, HLC_MACRO_NOT_DEFINED},` | ? |
| 27.2--gen_block_specify_err · 2/2 | ? | ? | `[SNT:PA5508] 27:4: Syntax error: mismatched input 'specify' expecting {';', 'default', 'extern', 'interface', 'virtual', 'class', 'checker', 'type', 'clocking', 'defparam', 'bind', 'const', 'function', 'static', 'rand', 'constraint', 'if', 'automatic', 'localparam', 'parameter', 'import', 'genvar', 'typedef', 'enum', 'struct', 'union', 'string', 'chandle', 'event', '[', 'byte', 'shortint', 'int', 'longint', 'integer', 'time', 'bit', 'logic', 'reg', 'shortreal', 'real', 'realtime', 'supply0', 'supply1', 'tri', 'triand', 'trior', 'tri0', 'tri1', 'wire', 'uwire', 'wand', 'wor', 'trireg', 'signed', 'unsigned', 'interconnect', 'var', '$', 'export', 'modport', DOLLAR_UNIT, '(*', 'assert', 'property', 'assume', 'cover', 'not', 'or', 'and', 'sequence', 'covergroup', 'begin', 'end', 'pulldown', 'pullup', 'cmos', 'rcmos', 'bufif0', 'bufif1', 'notif0', 'notif1', 'nmos', 'pmos', 'rnmos', 'rpmos', 'nand', 'nor', 'xor', 'xnor', 'buf', 'tranif0', 'tranif1', 'rtranif1', 'rtranif0', 'tran', 'rtran', 'generate', 'case', 'for', 'global', 'initial', 'assign', 'alias', 'always', 'always_comb', 'always_latch', 'always_ff', 'restrict', 'let', 'this', DOLLAR_ROOT, 'randomize', 'final', 'task', 'sample', 'nettype', ESCAPED_IDENTIFIER, SIMPLE_IDENTIFIER, HLC_MACRO_NOT_DEFINED},` • `[SNT:PA5508] 30:2: Syntax error: extraneous input 'end' expecting {';', 'default', 'module', 'endmodule', 'extern', 'macromodule', 'interface', 'program', 'virtual', 'class', 'timeunit', 'timeprecision', 'checker', 'type', 'clocking', 'defparam', 'bind', 'const', 'function', 'static', 'constraint', 'if', 'automatic', 'localparam', 'parameter', 'specparam', 'import', 'genvar', 'typedef', 'enum', 'struct', 'union', 'string', 'chandle', 'event', '[', 'byte', 'shortint', 'int', 'longint', 'integer', 'time', 'bit', 'logic', 'reg', 'shortreal', 'real', 'realtime', 'supply0', 'supply1', 'tri', 'triand', 'trior', 'tri0', 'tri1', 'wire', 'uwire', 'wand', 'wor', 'trireg', 'signed', 'unsigned', 'interconnect', 'var', '$', 'export', DOLLAR_UNIT, '(*', 'assert', 'property', 'assume', 'cover', 'not', 'or', 'and', 'sequence', 'covergroup', 'pulldown', 'pullup', 'cmos', 'rcmos', 'bufif0', 'bufif1', 'notif0', 'notif1', 'nmos', 'pmos', 'rnmos', 'rpmos', 'nand', 'nor', 'xor', 'xnor', 'buf', 'tranif0', 'tranif1', 'rtranif1', 'rtranif0', 'tran', 'rtran', 'generate', 'case', 'for', 'global', 'initial', 'assign', 'alias', 'always', 'always_comb', 'always_latch', 'always_ff', 'restrict', 'let', 'this', DOLLAR_ROOT, 'randomize', 'final', 'task', 'specify', 'sample', 'nettype', ESCAPED_IDENTIFIER, SIMPLE_IDENTIFIER, '`pragma', HLC_MACRO_NOT_DEFINED},` • `[NTE:CP5810] 24:27: Implicit port type (wire) for "b".` | ? |
| 27.2--gen_block_specparam_err · 2/2 | ? | ? | `[SNT:PA5508] 26:4: Syntax error: extraneous input 'specparam' expecting {';', 'default', 'extern', 'interface', 'virtual', 'class', 'checker', 'type', 'clocking', 'defparam', 'bind', 'const', 'function', 'static', 'rand', 'constraint', 'if', 'automatic', 'localparam', 'parameter', 'import', 'genvar', 'typedef', 'enum', 'struct', 'union', 'string', 'chandle', 'event', '[', 'byte', 'shortint', 'int', 'longint', 'integer', 'time', 'bit', 'logic', 'reg', 'shortreal', 'real', 'realtime', 'supply0', 'supply1', 'tri', 'triand', 'trior', 'tri0', 'tri1', 'wire', 'uwire', 'wand', 'wor', 'trireg', 'signed', 'unsigned', 'interconnect', 'var', '$', 'export', 'modport', DOLLAR_UNIT, '(*', 'assert', 'property', 'assume', 'cover', 'not', 'or', 'and', 'sequence', 'covergroup', 'begin', 'end', 'pulldown', 'pullup', 'cmos', 'rcmos', 'bufif0', 'bufif1', 'notif0', 'notif1', 'nmos', 'pmos', 'rnmos', 'rpmos', 'nand', 'nor', 'xor', 'xnor', 'buf', 'tranif0', 'tranif1', 'rtranif1', 'rtranif0', 'tran', 'rtran', 'generate', 'case', 'for', 'global', 'initial', 'assign', 'alias', 'always', 'always_comb', 'always_latch', 'always_ff', 'restrict', 'let', 'this', DOLLAR_ROOT, 'randomize', 'final', 'task', 'sample', 'nettype', ESCAPED_IDENTIFIER, SIMPLE_IDENTIFIER, HLC_MACRO_NOT_DEFINED},` • `[SNT:PA5508] 26:16: Syntax error: no viable alternative at input 'd =',` | ? |
| 27.2--gen_in_program · BUILD ERROR | ? | ? | none | ? |
| 27.2--gen_in_checker · 5/5 | ? | ? | none | ? |
| 27.2--gen_in_interface · 4/4 | ? | ? | none | ? |
| 27.2--gen_interface_modport_err · 2/3, 1 skipped | ? | ? | none | ? |
| 27.3--gen_block_upward_ref · 4/4 | ? | ? | none | ? |
| 27.3--gen_region_in_block_err · 1/2, 1 skipped | ? | ? | none | ? |
| 27.3--gen_region_nested_err · 1/2, 1 skipped | ? | ? | none | ? |
| 27.3--gen_region_no_endgenerate_err · 2/2 | ? | ? | `[SNT:PA5508] 27: Syntax error: extraneous input 'endmodule' expecting {';', 'default', 'extern', 'interface', 'virtual', 'class', 'checker', 'type', 'clocking', 'defparam', 'bind', 'const', 'function', 'static', 'rand', 'constraint', 'if', 'automatic', 'localparam', 'parameter', 'import', 'genvar', 'typedef', 'enum', 'struct', 'union', 'string', 'chandle', 'event', '[', 'byte', 'shortint', 'int', 'longint', 'integer', 'time', 'bit', 'logic', 'reg', 'shortreal', 'real', 'realtime', 'supply0', 'supply1', 'tri', 'triand', 'trior', 'tri0', 'tri1', 'wire', 'uwire', 'wand', 'wor', 'trireg', 'signed', 'unsigned', 'interconnect', 'var', '$', 'export', 'modport', DOLLAR_UNIT, '(*', 'assert', 'property', 'assume', 'cover', 'not', 'or', 'and', 'sequence', 'covergroup', 'begin', 'pulldown', 'pullup', 'cmos', 'rcmos', 'bufif0', 'bufif1', 'notif0', 'notif1', 'nmos', 'pmos', 'rnmos', 'rpmos', 'nand', 'nor', 'xor', 'xnor', 'buf', 'tranif0', 'tranif1', 'rtranif1', 'rtranif0', 'tran', 'rtran', 'generate', 'endgenerate', 'case', 'for', 'global', 'initial', 'assign', 'alias', 'always', 'always_comb', 'always_latch', 'always_ff', 'restrict', 'let', 'this', DOLLAR_ROOT, 'randomize', 'final', 'task', 'sample', 'nettype', ESCAPED_IDENTIFIER, SIMPLE_IDENTIFIER, HLC_MACRO_NOT_DEFINED},` | ? |
| 27.3--gen_region_optional · 5/5 | ? | ? | none | ? |
| 27.3--gen_scheme_constant · 6/6 | ? | ? | none | ? |
| 27.3--gen_scheme_nonconst_err · 2/4, 2 skipped | ? | ? | none | ? |
| 27.3--gen_scheme_sysfunc · 4/4 | ? | ? | none | ? |
| 27.4--gen_for_adder_2d_net · 7/7 | ? | ? | none | ? |
| 27.4--gen_for_adder_local_nets · 7/7 | ? | ? | none | ? |
| 27.4--gen_for_assign_localparam_err · 2/3, 1 skipped | ? | ? | none | ? |
| 27.4--gen_for_chain_ref · 4/5, 1 skipped | ? | ? | none | ? |
| 27.4--gen_for_dependent_bound · 3/4, 1 skipped | ? | ? | none | ? |
| 27.4--gen_for_genvar_in_block · 3/3 | ? | ? | none | ? |
| 27.4--gen_for_genvar_in_scheme · 4/4 | ? | ? | none | ? |
| 27.4--gen_for_genvar_ref_outside_err · 3/4, 1 skipped | ? | ? | none | ? |
| 27.4--gen_for_genvar_sequential_reuse · 2/2 | ? | ? | none | ? |
| 27.4--gen_for_genvar_undeclared_err · 4/4 | ? | ? | `[WRN:DV8514] 25:8: Failed to bind "k".` • `[WRN:DV8514] 25:15: Failed to bind "k".` • `[WRN:DV8514] 25:22: Failed to bind "k".` • `[WRN:DV8514] 25:26: Failed to bind "k".` • `[ERR:CP5828] 25:8: Undefined variable "k".` • `[ERR:CP5828] 25:22: Undefined variable "k".` • `[ERR:CP5828] 25:26: Undefined variable "k".` • `[ERR:CP5828] 25:15: Undefined variable "k".` | ? |
| 27.4--gen_for_genvar_x_err · 2/3, 1 skipped | ? | ? | none | ? |
| 27.4--gen_for_gray2bin · 8/9, 1 skipped | ? | ? | none | ? |
| 27.4--gen_for_hier_ref · 4/4 | ? | ? | none | ? |
| 27.4--gen_for_implicit_localparam · 4/7, 3 skipped | ? | ? | none | ? |
| 27.4--gen_for_index_not_genvar_err · 2/3, 1 skipped | ? | ? | none | ? |
| 27.4--gen_for_init_inc_mismatch_err · 2/3, 1 skipped | ? | ? | none | ? |
| 27.4--gen_for_init_nonconst_err · 2/3, 1 skipped | ? | ? | none | ? |
| 27.4--gen_for_init_self_ref_err · 2/3, 1 skipped | ? | ? | none | ? |
| 27.4--gen_for_iteration_forms · 7/7 | ? | ? | none | ? |
| 27.4--gen_for_multilevel · 6/6 | ? | ? | none | ? |
| 27.4--gen_for_name_conflict_array_err · 2/3, 1 skipped | ? | ? | none | ? |
| 27.4--gen_for_name_conflict_var_err · 2/3, 1 skipped | ? | ? | none | ? |
| 27.4--gen_for_nested_same_genvar_err · 2/3, 1 skipped | ? | ? | none | ? |
| 27.4--gen_for_nonterminating_err · 2/3, 1 skipped | ? | ? | none | ? |
| 27.4--gen_for_sparse · 3/3 | ? | ? | none | ? |
| 27.4--gen_for_unnamed_hier_ref_err · 2/3, 1 skipped | ? | ? | `[WRN:DV8514] 29:25: Failed to bind "v".` • `[WRN:DV8514] 29:14: Failed to bind "genblk1".` | ? |
| 27.4--gen_for_unnamed_single_item · 3/4, 1 skipped | ? | ? | none | ? |
| 27.5--gen_begin_end_not_direct · 3/3 | ? | ? | none | ? |
| 27.5--gen_case_adder · 7/7 | ? | ? | `[NTE:CP5810] 23:27: Implicit port type (wire) for "co".` • `[NTE:CP5810] 23:31: Implicit port type (wire) for "sum".` • `[NTE:CP5810] 24:27: Implicit port type (wire) for "co".` • `[NTE:CP5810] 24:44: Implicit port type (wire) for "sum".` • `[NTE:CP5810] 26:11: Implicit port type (wire) for "co".` • `[NTE:CP5810] 26:30: Implicit port type (wire) for "sum".` • `[NTE:CP5810] 29:11: Implicit port type (wire) for "co".` • `[NTE:CP5810] 29:34: Implicit port type (wire) for "sum".` | ? |
| 27.5--gen_case_in_case · 3/4, 1 failed | ? | ? | `[ERR:DL2516] 26:7: Model property "CaseItem/vpiStmt" has an invalid value of type "GenCase".` • `[ERR:DL2516] 39:8: Model property "CaseItem/vpiStmt" has an invalid value of type "GenIf".` | ? |
| 27.5--gen_case_no_default · 2/2 | ? | ? | none | ? |
| 27.5--gen_cond_hier_ref · 3/3 | ? | ? | none | ? |
| 27.5--gen_cond_loop_inside · 4/4 | ? | ? | none | ? |
| 27.5--gen_cond_name_other_construct_err · 2/3, 1 skipped | ? | ? | none | ? |
| 27.5--gen_cond_name_vs_decl_err · 2/3, 1 skipped | ? | ? | none | ? |
| 27.5--gen_cond_unnamed_hier_ref_err · 2/3, 1 skipped | ? | ? | `[WRN:DV8514] 29:14: Failed to bind "genblk1".` • `[WRN:DV8514] 29:22: Failed to bind "v".` | ? |
| 27.5--gen_direct_nesting_name_err · 2/3, 1 skipped | ? | ? | none | ? |
| 27.5--gen_else_if_chain · 3/3 | ? | ? | none | ? |
| 27.5--gen_if_dangling_else · 3/3 | ? | ? | none | ? |
| 27.5--gen_if_else_if_case · 7/7 | ? | ? | none | ? |
| 27.5--gen_if_multiplier · 9/9 | ? | ? | `[NTE:CP5810] 25:33: Implicit port type (wire) for "product".` • `[NTE:CP5810] 30:33: Implicit port type (wire) for "product".` | ? |
| 27.5--gen_loop_not_direct · 3/3 | ? | ? | none | ? |
| 27.5--gen_recursive_instance · 4/5, 1 skipped | ? | ? | none | ? |
| 27.6--gen_external_names · 5/6, 1 skipped | ? | ? | none | ? |
| 27.6--gen_external_names_case · 2/3, 1 skipped | ? | ? | none | ? |
| 27.6--gen_external_names_conflict · 3/4, 1 skipped | ? | ? | none | ? |
| 27.6--gen_external_names_two_zeros · 2/3, 1 skipped | ? | ? | none | ? |
