| Program · cases | Asserts, in line with the LRM | Asserts against or differently from the LRM | HLC messages in the run log | Known issues |
|---|---|---|---|---|
| 26.2--package-decl · 8/8 | ? | ? | none | ? |
| 26.2--pkg_anonymous_program · 3/3 | ? | ? | `[WRN:CP5815] 31:9: Using programs is discouraged "tb", programs are obsoleted by UVM.` | ? |
| 26.2--pkg_anonymous_program_from_module_err · 2/2 | ? | ? | `[ERR:CP6016] 33:11: "f" is declared in an anonymous program and cannot be referenced outside a program.` | ? |
| 26.2--pkg_automatic · 3/3 | ? | ? | none | ? |
| 26.2--pkg_complex_example · 5/5 | ? | ? | none | ? |
| 26.2--pkg_cu_ref_err · 0/2, 2 skipped | ? | ? | none | ? |
| 26.2--pkg_hier_ref_err · 0/2, 2 skipped | ? | ? | none | ? |
| 26.2--pkg_initial_err · 2/2 | ? | ? | `[SNT:PA5508] 26:2: Syntax error: extraneous input 'initial' expecting {';', 'interface', 'program', 'virtual', 'class', 'endpackage', 'timeunit', 'timeprecision', 'checker', 'type', 'bind', 'const', 'function', 'static', 'constraint', 'automatic', 'localparam', 'parameter', 'specparam', 'import', 'typedef', 'enum', 'struct', 'union', 'string', 'chandle', 'event', '[', 'byte', 'shortint', 'int', 'longint', 'integer', 'time', 'bit', 'logic', 'reg', 'shortreal', 'real', 'realtime', 'supply0', 'supply1', 'tri', 'triand', 'trior', 'tri0', 'tri1', 'wire', 'uwire', 'wand', 'wor', 'trireg', 'signed', 'unsigned', 'interconnect', 'var', 'export', DOLLAR_UNIT, '(*', 'property', 'sequence', 'covergroup', 'let', 'this', 'randomize', 'task', 'sample', 'nettype', ESCAPED_IDENTIFIER, SIMPLE_IDENTIFIER},` | ? |
| 26.2--pkg_items · 8/8 | ? | ? | none | ? |
| 26.2--pkg_net_cont_assign_err · 0/2, 2 skipped | ? | ? | none | ? |
| 26.2--pkg_timeunit_mismatch_err · 3/3 | ? | ? | `[ERR:CP5840] 27:3: Illegal timescale: p.` | ? |
| 26.2--pkg_timeunits · 2/2 | ? | ? | none | ? |
| 26.3--package-ref · 8/8 | ? | ? | none | ? |
| 26.3--pkg_call_binds_later_local · 2/2 | ? | ? | none | ? |
| 26.3--pkg_enum_literal_import · BUILD ERROR | ? | ? | none | ? |
| 26.3--pkg_enum_type_import_err · 5/8, 3 failed | ? | ? | none | ? |
| 26.3--pkg_explicit_import · BUILD ERROR | ? | ? | none | ? |
| 26.3--pkg_explicit_import_only_named_err · 4/4 | ? | ? | `[WRN:DV8514] 32:11: Failed to bind "y".` • `[ERR:CP5828] 32:11: Undefined variable "y".` | ? |
| 26.3--pkg_import_hier_ref_err · 1/2, 1 skipped | ? | ? | none | ? |
| 26.3--pkg_import_in_class_err · 3/3 | ? | ? | `[ERR:CP5986] 29:10: Illegal import in class scope: p.` | ? |
| 26.3--pkg_import_local_conflict_err · 0/2, 2 failed | ? | ? | none | ? |
| 26.3--pkg_import_same_twice · 3/3 | ? | ? | none | ? |
| 26.3--pkg_import_two_pkgs_err · 0/2, 2 failed | ? | ? | none | ? |
| 26.3--pkg_scope_resolution · 4/4 | ? | ? | none | ? |
| 26.3--pkg_wildcard_example1 · 2/3, 1 failed | ? | ? | none | ? |
| 26.3--pkg_wildcard_example1_err · BUILD ERROR | ? | ? | none | ? |
| 26.3--pkg_wildcard_example2 · 1/2, 1 failed | ? | ? | none | ? |
| 26.3--pkg_wildcard_example3 · 1/2, 1 failed | ? | ? | none | ? |
| 26.3--pkg_wildcard_example4 · BUILD ERROR | ? | ? | none | ? |
| 26.4--pkg_body_import_after_ports_err · 0/2, 2 failed | ? | ? | none | ? |
| 26.4--pkg_header_import_body · 3/3 | ? | ? | none | ? |
| 26.4--pkg_header_import_conflict_err · 0/2, 2 failed | ? | ? | none | ? |
| 26.4--pkg_header_import_example · 4/4 | ? | ? | `[NTE:CP5810] 38:23: Implicit port type (wire) for "result".` | ? |
| 26.4--pkg_header_import_interface · 4/4 | ? | ? | none | ? |
| 26.4--pkg_header_import_multiple · 4/4 | ? | ? | none | ? |
| 26.4--pkg_header_import_no_ports_err · 2/2 | ? | ? | `[SNT:PA5508] 29: Syntax error: no viable alternative at input 'module m import p::*;\nendmodule',` • `[SNT:PA5508] 29: Syntax error: extraneous input 'endmodule' expecting <EOF>,` | ? |
| 26.4--pkg_header_import_nonansi · 3/3 | ? | ? | none | ? |
| 26.4--pkg_header_import_param · 4/4 | ? | ? | none | ? |
| 26.4--pkg_header_import_program · 5/5 | ? | ? | `[WRN:CP5815] 27:9: Using programs is discouraged "prg", programs are obsoleted by UVM.` | ? |
| 26.5--pkg_explicit_after_wildcard · BUILD ERROR | ? | ? | none | ? |
| 26.5--pkg_explicit_after_wildcard_ref_err · 1/3, 2 failed | ? | ? | none | ? |
| 26.5--pkg_explicit_local_decl_err · 0/2, 2 failed | ? | ? | none | ? |
| 26.5--pkg_explicit_no_decl · 2/2 | ? | ? | none | ? |
| 26.5--pkg_explicit_two_explicit_err · 0/2, 2 failed | ? | ? | none | ? |
| 26.5--pkg_qualified_explicit_import · 4/4 | ? | ? | none | ? |
| 26.5--pkg_qualified_local_decl · 4/4 | ? | ? | none | ? |
| 26.5--pkg_qualified_no_decl_err · 4/4 | ? | ? | `[WRN:DV8514] 40:9: Failed to bind "c".` • `[ERR:CP5828] 40:9: Undefined variable "c".` | ? |
| 26.5--pkg_qualified_wildcard_import · 4/4 | ? | ? | none | ? |
| 26.5--pkg_wildcard_explicit_import · BUILD ERROR | ? | ? | none | ? |
| 26.5--pkg_wildcard_local_decl · 3/3 | ? | ? | none | ? |
| 26.5--pkg_wildcard_no_decl · 3/3 | ? | ? | none | ? |
| 26.5--pkg_wildcard_two_wildcards_err · 1/3, 2 failed | ? | ? | none | ? |
| 26.6--package-export · 13/13 | ? | ? | none | ? |
| 26.6--pkg_export_all_unreferenced_err · 0/2, 2 failed | ? | ? | none | ? |
| 26.6--pkg_export_assertion_items · BUILD ERROR | ? | ? | none | ? |
| 26.6--pkg_export_assertion_items_unreferenced_err · BUILD ERROR | ? | ? | none | ? |
| 26.6--pkg_export_before_import · 3/3 | ? | ? | none | ? |
| 26.6--pkg_export_chain · BUILD ERROR | ? | ? | none | ? |
| 26.6--pkg_export_decl_after_err · 0/2, 2 failed | ? | ? | none | ? |
| 26.6--pkg_export_in_module_err · 2/2 | ? | ? | `[SNT:PA5508] 30:9: Syntax error: missing QUOTED_STRING at 'p1',` • `[SNT:PA5508] 30:11: Syntax error: mismatched input '::' expecting '=',` | ? |
| 26.6--pkg_export_list · 4/4 | ? | ? | none | ? |
| 26.6--pkg_export_not_candidate_err · 0/2, 2 failed | ? | ? | none | ? |
| 26.6--pkg_export_other_package_err · 0/2, 2 failed | ? | ? | none | ? |
| 26.6--pkg_export_unreferenced_candidate · 3/3 | ? | ? | none | ? |
| 26.6--pkg_export_unreferenced_rebind · BUILD ERROR | ? | ? | none | ? |
| 26.6--pkg_export_wildcard_unreferenced_err · 2/4, 2 failed | ? | ? | none | ? |
| 26.6--pkg_no_export_not_visible_err · 3/3 | ? | ? | `[WRN:DV8514] 36:11: Failed to bind "x".` • `[ERR:CP5828] 36:11: Undefined variable "x".` | ? |
| 26.7--pkg_std_add_decl_err · 3/3 | ? | ? | `[ERR:CP5830] Multiply defined package: "std", 24:1: previous definition.` • `[ERR:CP5835] Colliding compilation unit name: "std", 24:1: previous usage.` | ? |
| 26.7--pkg_std_class_types · 4/4 | ? | ? | none | ? |
| 26.7--pkg_std_explicit_import · 3/3 | ? | ? | none | ? |
| 26.7--pkg_std_in_class · 2/2 | ? | ? | none | ? |
| 26.7--pkg_std_in_package · 2/2 | ? | ? | none | ? |
| 26.7--pkg_std_process_self · 3/3 | ? | ? | none | ? |
| 26.7--pkg_std_qualified_types · 5/5 | ? | ? | none | ? |
| 26.7--pkg_std_randomize_call · 3/3 | ? | ? | none | ? |
| 26.7--pkg_std_undefined_member_err · 3/3 | ? | ? | `[ERR:DL2510] 25:3: Unknown or undefined type "std::no_such_t".` | ? |
| 26.7--pkg_std_user_class_shadows · 3/3 | ? | ? | none | ? |
| 26.7--pkg_std_user_class_shadows_cu · 3/3 | ? | ? | none | ? |
| 26.7--pkg_std_weak_reference · 3/3 | ? | ? | none | ? |
