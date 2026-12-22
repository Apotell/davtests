| Program · cases | Asserts, in line with the LRM | Asserts against or differently from the LRM | HLC messages in the run log | Known issues |
|---|---|---|---|---|
| 23.2--macromodule-definition · 2/2 | ? | ? | none | ? |
| 23.2--module-definition · 6/6 | ? | ? | none | ? |
| macromodule_keyword_basic · 5/5 | ? | ? | none | ? |
| module_keyword_basic · 6/6 | ? | ? | none | ? |
| header_ansi_basic · 7/7 | ? | ? | `[NTE:CP5810] 20:26: Implicit port type (wire) for "b".` | ? |
| header_lifetime_automatic · 8/8 | ? | ? | none | ? |
| header_non_ansi_basic · 7/7 | ? | ? | none | ? |
| header_package_import · 6/6 | ? | ? | none | ? |
| header_timeunits_declaration · 6/6 | ? | ? | none | ? |
| header_wildcard_ports · 3/6, 3 skipped | ? | ? | none | ? |
| 23.2.2--ic_ansi_ports · 8/8 | ? | ? | `[NTE:CP5810] 61:29: Implicit port type (wire) for "p".` • `[NTE:CP5810] 65:27: Implicit port type (wire) for "p".` | ? |
| 23.2.2--ic_err_port_declarations · 8/8 | ? | ? | `[ERR:CP5990] 32:43: Illegal signed on interconnect port "a": an interconnect port has no data type.` • `[ERR:CP6013] 36:34: Illegal default value on interconnect port "b".` • `[ERR:CP5865] 41:10: Illegal use of interconnect net y.` • `[ERR:CP5865] 47:19: Illegal use of interconnect net a.` • `[ERR:CP5865] 52:26: Illegal use of interconnect net a.` • `[WRN:DL2514] 58:9: Critical: Signed vs Unsigned port connection "w4".` | ? |
| 23.2.2--ic_non_ansi_ports · 8/8 | ? | ? | `[NTE:CP5810] 47:25: Implicit port type (wire) for "p".` • `[NTE:CP5810] 50:31: Implicit port type (wire) for "p".` | ? |
| port_count_256 · 3/3 | ? | ? | none | ? |
| port_data_types · 6/6 | ? | ? | none | ? |
| port_event · 0/2, 2 skipped | ? | ? | `[SNT:PA5508] 20:15: Syntax error: no viable alternative at input 'input event',` • `[SNT:PA5508] 20:22: Syntax error: extraneous input ')' expecting ';',` | ? |
| port_unpacked_array · 3/3 | ? | ? | none | ? |
| non_ansi_complete_port_redeclared · 3/3 | ? | ? | `[ERR:CP5994] 22:8: Illegal redeclaration of port "a": its port declaration already gives its net or variable type, 21:3: port declared here.` | ? |
| non_ansi_complex_ports · 6/6 | ? | ? | none | ? |
| non_ansi_duplicate_port_decl · 3/3 | ? | ? | `[ERR:CP5991] 22:9: Port "aport" is declared more than once: a port shall have only one port declaration.` | ? |
| non_ansi_duplicate_port_direction · 3/3 | ? | ? | `[ERR:CP5991] 23:10: Port "aport" is declared more than once: a port shall have only one port declaration.` | ? |
| non_ansi_duplicate_port_name · 4/4 | ? | ? | `[ERR:CP5992] 19:18: Duplicate port name "p" in the list of ports, 19:11: previous port.` • `[ERR:CP5941] 19:18: Duplicate p, 19:11: previous declaration.` | ? |
| non_ansi_empty_port · 6/6 | ? | ? | none | ? |
| non_ansi_escaped_identifier · 4/4 | ? | ? | none | ? |
| non_ansi_explicit_named · 5/5 | ? | ? | none | ? |
| non_ansi_interconnect_signed · 3/3 | ? | ? | `[ERR:CP5990] 20:29: Illegal signed on interconnect port "a": an interconnect port has no data type.` | ? |
| non_ansi_interface_port · 4/4 | ? | ? | none | ? |
| non_ansi_mixed_direction · 5/5 | ? | ? | none | ? |
| non_ansi_mixed_direction_write · 2/2 | ? | ? | `[ERR:CP5860] 28:5: Illegal assignment to input port a.` | ? |
| non_ansi_port_directions · 4/4 | ? | ? | none | ? |
| non_ansi_range_mismatch · 2/3, 1 skipped | ? | ? | none | ? |
| non_ansi_same_input · 5/5 | ? | ? | none | ? |
| non_ansi_same_port · 5/5 | ? | ? | none | ? |
| non_ansi_signedness · 7/7 | ? | ? | none | ? |
| non_ansi_signedness_output · 5/5 | ? | ? | none | ? |
| non_ansi_split_ports · 5/5 | ? | ? | none | ? |
| non_ansi_undeclared_port · 2/2 | ? | ? | `[ERR:CP5993] 21:13: Port "b" has no port declaration: it shall be declared as input, output, inout, ref or an interface port.` | ? |
| non_ansi_undeclared_port_expression · 4/4 | ? | ? | `[ERR:CP5993] 22:12: Port "b" has no port declaration: it shall be declared as input, output, inout, ref or an interface port.` • `[ERR:CP5993] 25:16: Port "c" has no port declaration: it shall be declared as input, output, inout, ref or an interface port.` • `[ERR:CP5993] 29:20: Port "f" has no port declaration: it shall be declared as input, output, inout, ref or an interface port.` • `[WRN:DV8514] 22:12: Failed to bind "b".` • `[WRN:DV8514] 25:16: Failed to bind "c".` • `[WRN:DV8514] 29:20: Failed to bind "f".` • `[WRN:DV8514] 35:14: Failed to bind "N".` • `[ERR:CP5828] 35:14: Undefined variable "N".` | ? |
| ansi_explicit_named · 7/7 | ? | ? | none | ? |
| ansi_generic_interface · 5/5 | ? | ? | none | ? |
| ansi_inout_variable · 2/2 | ? | ? | `[ERR:CP5861] 19:26: Illegal variable connected to inout port x.` | ? |
| ansi_mixed_styles · 2/2 | ? | ? | `[SNT:PA5508] 21:2: Syntax error: extraneous input 'input' expecting {';', 'default', 'module', 'endmodule', 'extern', 'macromodule', 'interface', 'program', 'virtual', 'class', 'timeunit', 'timeprecision', 'checker', 'type', 'clocking', 'defparam', 'bind', 'const', 'function', 'static', 'constraint', 'if', 'automatic', 'localparam', 'parameter', 'specparam', 'import', 'genvar', 'typedef', 'enum', 'struct', 'union', 'string', 'chandle', 'event', '[', 'byte', 'shortint', 'int', 'longint', 'integer', 'time', 'bit', 'logic', 'reg', 'shortreal', 'real', 'realtime', 'supply0', 'supply1', 'tri', 'triand', 'trior', 'tri0', 'tri1', 'wire', 'uwire', 'wand', 'wor', 'trireg', 'signed', 'unsigned', 'interconnect', 'var', '$', 'export', DOLLAR_UNIT, '(*', 'assert', 'property', 'assume', 'cover', 'not', 'or', 'and', 'sequence', 'covergroup', 'pulldown', 'pullup', 'cmos', 'rcmos', 'bufif0', 'bufif1', 'notif0', 'notif1', 'nmos', 'pmos', 'rnmos', 'rpmos', 'nand', 'nor', 'xor', 'xnor', 'buf', 'tranif0', 'tranif1', 'rtranif1', 'rtranif0', 'tran', 'rtran', 'generate', 'case', 'for', 'global', 'initial', 'assign', 'alias', 'always', 'always_comb', 'always_latch', 'always_ff', 'restrict', 'let', 'this', DOLLAR_ROOT, 'randomize', 'final', 'task', 'specify', 'sample', 'nettype', ESCAPED_IDENTIFIER, SIMPLE_IDENTIFIER, '`pragma', HLC_MACRO_NOT_DEFINED},` • `[SNT:PA5508] 21:9: Syntax error: no viable alternative at input 'a;',` • `[NTE:CP5810] 20:10: Implicit port type (wire) for "a".` • `[ERR:DV8501] Invalid name: id:52, type:RefTypespec, name:, relation:vpiTypespec.` • `[ERR:DV8501] Invalid name: id:53, type:RefTypespec, name:, relation:vpiTypespec.` • `[ERR:DV8501] 20:10: Invalid name: id:55, type:RefTypespec, name:, relation:vpiTypespec.` | ? |
| ansi_output_net_initialized · 2/2 | ? | ? | `[ERR:CP5987] 19:26: Illegal initializer on output net port "x": only an output variable port can be initialized and only an input port can have a default value.` • `[NTE:CP5810] 19:22: Implicit port type (wire) for "x".` | ? |
| ansi_output_variable_initialized · 2/2 | ? | ? | none | ? |
| ansi_port_redeclared · 4/4 | ? | ? | `[ERR:CP5988] 20:14: Illegal redeclaration of ANSI port "a" in the body, 19:22: port declared here.` • `[ERR:CP5941] 20:14: Duplicate a, 19:22: previous declaration.` | ? |
| ansi_ref_net · 2/2 | ? | ? | `[ERR:CP5989] 19:25: Illegal net on ref port "x": a ref port shall be a variable.` | ? |
| ansi_shared_attributes · 5/5 | ? | ? | `[NTE:CP5810] 22:26: Implicit port type (wire) for "e".` • `[NTE:CP5810] 23:37: Implicit port type (wire) for "f".` • `[NTE:CP5810] 23:40: Implicit port type (wire) for "g".` • `[NTE:CP5810] 24:33: Implicit port type (wire) for "h".` | ? |
| generic_interface_non_ansi · 2/2 | ? | ? | `[SNT:PA5508] 21: Syntax error: no viable alternative at input 'module m(d);\n  interface d;\nendmodule',` • `[SNT:PA5508] 21: Syntax error: mismatched input 'endmodule' expecting {';', 'default', 'extern', 'interface', 'endinterface', 'program', 'virtual', 'class', 'timeunit', 'timeprecision', 'checker', 'type', 'clocking', 'bind', 'const', 'function', 'static', 'constraint', 'if', 'automatic', 'localparam', 'parameter', 'specparam', 'import', 'genvar', 'typedef', 'enum', 'struct', 'union', 'string', 'chandle', 'event', '[', 'byte', 'shortint', 'int', 'longint', 'integer', 'time', 'bit', 'logic', 'reg', 'shortreal', 'real', 'realtime', 'supply0', 'supply1', 'tri', 'triand', 'trior', 'tri0', 'tri1', 'wire', 'uwire', 'wand', 'wor', 'trireg', 'signed', 'unsigned', 'interconnect', 'var', '$', 'export', 'modport', DOLLAR_UNIT, '(*', 'assert', 'property', 'assume', 'cover', 'sequence', 'covergroup', 'generate', 'case', 'for', 'global', 'initial', 'assign', 'alias', 'always', 'always_comb', 'always_latch', 'always_ff', 'restrict', 'let', 'this', DOLLAR_ROOT, 'randomize', 'final', 'task', 'sample', 'nettype', ESCAPED_IDENTIFIER, SIMPLE_IDENTIFIER, HLC_MACRO_NOT_DEFINED},` | ? |
| inherited_direction · 3/3 | ? | ? | none | ? |
| port_rules_default_nettype · 8/8 | ? | ? | `[NTE:CP5810] 22:26: Implicit port type (wire) for "b".` | ? |
| port_rules_interconnect_inherited · 8/8 | ? | ? | none | ? |
| port_rules_mh0 · 8/8 | ? | ? | none | ? |
| port_rules_mh1 · 8/8 | ? | ? | none | ? |
| port_rules_mh10 · 8/8 | ? | ? | `[NTE:CP5810] 19:33: Implicit port type (wire) for "x".` | ? |
| port_rules_mh11 · 8/8 | ? | ? | none | ? |
| port_rules_mh12 · 8/8 | ? | ? | none | ? |
| port_rules_mh13 · 8/8 | ? | ? | none | ? |
| port_rules_mh14 · 8/8 | ? | ? | `[NTE:CP5810] 19:21: Implicit port type (wire) for "y".` | ? |
| port_rules_mh15 · 8/8 | ? | ? | none | ? |
| port_rules_mh16 · 8/8 | ? | ? | none | ? |
| port_rules_mh17 · 8/8 | ? | ? | none | ? |
| port_rules_mh18 · 8/8 | ? | ? | `[NTE:CP5810] 19:24: Implicit port type (wire) for "x".` | ? |
| port_rules_mh19 · 8/8 | ? | ? | `[NTE:CP5810] 19:33: Implicit port type (wire) for "x".` | ? |
| port_rules_mh2 · 8/8 | ? | ? | none | ? |
| port_rules_mh20 · 8/8 | ? | ? | none | ? |
| port_rules_mh21 · 8/8 | ? | ? | none | ? |
| port_rules_mh22 · 8/8 | ? | ? | none | ? |
| port_rules_mh3 · 8/8 | ? | ? | none | ? |
| port_rules_mh4 · 2/2 | ? | ? | `[ERR:CP5861] 19:16: Illegal variable connected to inout port x.` | ? |
| port_rules_mh5 · 8/8 | ? | ? | none | ? |
| port_rules_mh6 · 8/8 | ? | ? | none | ? |
| port_rules_mh7 · 8/8 | ? | ? | none | ? |
| port_rules_mh8 · 8/8 | ? | ? | `[NTE:CP5810] 18:19: Implicit port type (wire) for "x".` | ? |
| port_rules_mh9 · 8/8 | ? | ? | `[NTE:CP5810] 18:23: Implicit port type (wire) for "x".` | ? |
| port_rules_mh_nonansi · 8/8 | ? | ? | none | ? |
| default_value_inout_illegal · 2/2 | ? | ? | `[ERR:CP5987] 19:32: Illegal initializer on inout port "io": only an output variable port can be initialized and only an input port can have a default value.` • `[NTE:CP5810] 19:27: Implicit port type (wire) for "io".` | ? |
| default_value_input_variable · 6/7, 1 skipped | ? | ? | none | ? |
| default_value_interconnect_illegal · 2/2 | ? | ? | `[ERR:CP6013] 19:33: Illegal default value on interconnect port "a".` | ? |
| default_value_non_ansi_illegal · 3/3 | ? | ? | `[SNT:PA5508] 20:16: Syntax error: mismatched input '=' expecting ';',` | ? |
| default_value_not_constant_illegal · 4/4 | ? | ? | `[ERR:CP5881] 21:32: Constant expression required: g.` | ? |
| default_value_ref_illegal · 2/2 | ? | ? | `[ERR:CP5987] 19:30: Illegal initializer on ref port "r": only an output variable port can be initialized and only an input port can have a default value.` | ? |
| default_value_scope · 8/9, 1 skipped | ? | ? | none | ? |
| default_value_unpacked_illegal · 1/2, 1 skipped | ? | ? | none | ? |
| parameter_port_list_empty · 7/7 | ? | ? | none | ? |
| parameter_port_type_parameter · 6/7, 1 skipped | ? | ? | none | ? |
| parameter_port_typed · 8/9, 1 skipped | ? | ? | none | ? |
| parameterized_ansi · 11/12, 1 skipped | ? | ? | `[NTE:CP5810] 24:23: Implicit port type (wire) for "empty".` | ? |
| parameterized_localparam · 9/10, 1 skipped | ? | ? | none | ? |
| parameterized_non_ansi · 9/10, 1 skipped | ? | ? | none | ? |
| ansi_body_port_declaration_illegal · 3/3 | ? | ? | `[SNT:PA5508] 21:2: Syntax error: extraneous input 'input' expecting {';', 'default', 'module', 'endmodule', 'extern', 'macromodule', 'interface', 'program', 'virtual', 'class', 'timeunit', 'timeprecision', 'checker', 'type', 'clocking', 'defparam', 'bind', 'const', 'function', 'static', 'constraint', 'if', 'automatic', 'localparam', 'parameter', 'specparam', 'import', 'genvar', 'typedef', 'enum', 'struct', 'union', 'string', 'chandle', 'event', '[', 'byte', 'shortint', 'int', 'longint', 'integer', 'time', 'bit', 'logic', 'reg', 'shortreal', 'real', 'realtime', 'supply0', 'supply1', 'tri', 'triand', 'trior', 'tri0', 'tri1', 'wire', 'uwire', 'wand', 'wor', 'trireg', 'signed', 'unsigned', 'interconnect', 'var', '$', 'export', DOLLAR_UNIT, '(*', 'assert', 'property', 'assume', 'cover', 'not', 'or', 'and', 'sequence', 'covergroup', 'pulldown', 'pullup', 'cmos', 'rcmos', 'bufif0', 'bufif1', 'notif0', 'notif1', 'nmos', 'pmos', 'rnmos', 'rpmos', 'nand', 'nor', 'xor', 'xnor', 'buf', 'tranif0', 'tranif1', 'rtranif1', 'rtranif0', 'tran', 'rtran', 'generate', 'case', 'for', 'global', 'initial', 'assign', 'alias', 'always', 'always_comb', 'always_latch', 'always_ff', 'restrict', 'let', 'this', DOLLAR_ROOT, 'randomize', 'final', 'task', 'specify', 'sample', 'nettype', ESCAPED_IDENTIFIER, SIMPLE_IDENTIFIER, '`pragma', HLC_MACRO_NOT_DEFINED},` • `[SNT:PA5508] 21:9: Syntax error: no viable alternative at input 'b;',` | ? |
| items_behavior · 7/7 | ? | ? | none | ? |
| items_clocking_assertions · 3/4, 1 skipped | ? | ? | none | ? |
| items_declarations · 6/6 | ? | ? | none | ? |
| items_generate · 6/7, 1 skipped | ? | ? | none | ? |
| items_instances · 5/6, 1 skipped | ? | ? | `[WRN:CP5815] 30:9: Using programs is discouraged "prg", programs are obsoleted by UVM.` | ? |
| items_specify · 2/4, 2 skipped | ? | ? | `[NTE:CP5810] 19:26: Implicit port type (wire) for "b".` • `[WRN:DV8514] 23:17: Failed to bind "tRise".` • `[WRN:DV8514] 23:24: Failed to bind "tFall".` | ? |
| timeunits_mismatch_illegal · 3/3 | ? | ? | `[ERR:CP5840] 23:3: Illegal timescale: m.` | ? |
| timeunits_repeated · 3/3 | ? | ? | none | ? |
| root_path · 5/8, 3 skipped | ? | ? | none | ? |
| top_level_multiple · 3/8, 5 skipped | ? | ? | none | ? |
| top_level_none_illegal · 1/2, 1 skipped | ? | ? | `[WRN:EL6907] No top level module in design.` • `[ERR:EL6908] 25:5: Instantiation loop for "a", 21:5: previous instantiation.` | ? |
| top_level_single · 3/8, 5 skipped | ? | ? | none | ? |
| top_level_ungenerated_instance · 3/5, 2 skipped | ? | ? | none | ? |
| forward_reference · 3/6, 3 skipped | ? | ? | none | ? |
| instance_array · 3/7, 4 skipped | ? | ? | `[NTE:CP5810] 19:32: Implicit port type (wire) for "o".` | ? |
| mixed_connections_illegal · 3/3 | ? | ? | `[SNT:PA5508] 24:11: Syntax error: no viable alternative at input 'm u1 (x, .',` | ? |
| multiple_instances · 3/6, 3 skipped | ? | ? | `[NTE:CP5810] 21:23: Implicit port type (wire) for "q".` • `[NTE:CP5810] 21:26: Implicit port type (wire) for "qbar".` | ? |
| no_parentheses_illegal · 2/3, 1 skipped | ? | ? | none | ? |
| parameter_assignments · 6/10, 4 skipped | ? | ? | none | ? |
| portless_parentheses · 3/6, 3 skipped | ? | ? | none | ? |
| ports_on_portless_illegal · 3/3 | ? | ? | `[ERR:CP5983] 24:15: Port connection of instance "u1" has no matching port in "empty_m".` • `[ERR:DV8501] Invalid name: id:52, type:RefObj, name:, relation:vpiLowConn.` | ? |
| wildcard_twice_illegal · 2/3, 1 skipped | ? | ? | none | ? |
| 23.3.3--ic_err_variable_connections · 7/7 | ? | ? | `[ERR:CP6008] 53:12: Illegal connection between variable "v" and interconnect "p".` • `[ERR:CP5861] 55:12: Illegal variable connected to inout port p.` • `[ERR:CP6008] 57:14: Illegal connection between variable "o" and interconnect "n3".` • `[ERR:CP6008] 59:15: Illegal connection between variable "o" and interconnect "n4".` • `[ERR:CP6008] 61:15: Illegal connection between variable "r" and interconnect "n5".` | ? |
| 23.3.3.4--if_err_module_port_connections · 6/6 | ? | ? | `[ERR:CP5948] 45:7: Missing argument for formal b.` • `[ERR:CP5948] 47:7: Missing argument for formal b.` • `[ERR:CP6010] 49:13: Illegal connection of "ib" to interface port "b".` • `[ERR:CP6010] 51:13: Illegal connection of "not_an_if" to interface port "b".` | ? |
| 23.3.3.7.1--ic_err_unresolved · 1/2, 1 skipped | ? | ? | none | ? |
| 23.3.3.7.1--ic_merge_net_types · 4/4 | ? | ? | `[NTE:CP5810] 30:24: Implicit port type (wire) for "w".` • `[NTE:CP5810] 34:24: Implicit port type (wire) for "w".` • `[NTE:CP5810] 38:27: Implicit port type (wire) for "t".` • `[NTE:CP5810] 41:27: Implicit port type (wire) for "w".` | ? |
| 23.3.3.7.1--ic_port_connection_styles · 6/6 | ? | ? | `[NTE:CP5810] 30:24: Implicit port type (wire) for "p".` | ? |
| 23.3.3.7.2--ic_primitive_terminals · 5/5 | ? | ? | none | ? |
| illegal_bind · 5/5 | ? | ? | `[WRN:CP5815] 26:9: Using programs is discouraged "prg", programs are obsoleted by UVM.` • `[ERR:CP5975] 40:6: Illegal bind directive: prg.` • `[ERR:CP5975] 41:21: Illegal bind directive: u_clash.` • `[ERR:CP5975] 42:21: Illegal bind directive: sig.` | ? |
