| Program · cases | Asserts, in line with the LRM | Asserts against or differently from the LRM | HLC messages in the run log | Known issues |
|---|---|---|---|---|
| 22.3--resetall_basic · 12/12 | ? | ? | none | ? |
| 22.3--resetall_illegal · 11/11 | ? | ? | `[ERR:PP5221] 19:1: Illegal directive in design element "`resetall".` | ? |
| 22.3--resetall_multiple · 10/10 | ? | ? | none | ? |
| 22.4--check_included_definitions · 14/15, 1 skipped | ? | ? | none | ? |
| 22.4--include_basic · 10/10 | ? | ? | none | ? |
| 22.4--include_basic_rpath · 10/10 | ? | ? | none | ? |
| 22.4--include_from_other_directory · 13/13 | ? | ? | none | ? |
| 22.4--include_two_in_one_line · 9/10, 1 skipped | ? | ? | `[ERR:PP5202] 8:1: Cannot open include file "dummy_include.sv".` • `[ERR:PP5202] 8:29: Cannot open include file "dummy_include.sv".` | ? |
| 22.4--include_via_define · 11/11 | ? | ? | none | ? |
| 22.4--include_with_comment · 10/10 | ? | ? | none | ? |
| defs · 6/6 | ? | ? | none | ? |
| dummy_include · 5/5 | ? | ? | none | ? |
| include_empty_macro · 1/1 | ? | ? | `[ERR:PP5220] 21:10: Invalid include filename.` | ? |
| recursive_include · 1/1 | ? | ? | `[FTL:PP5227] 19:1: Recursive include directive for file "$Source01/22.4--recursive-include.svh",` | ? |
| 22.5.1--define · 8/8 | ? | ? | none | ? |
| 22.5.1--define-expansion_1 · 10/11, 1 skipped | ? | ? | none | ? |
| 22.5.1--define-expansion_10 · 13/14, 1 skipped | ? | ? | none | ? |
| 22.5.1--define-expansion_11 · 12/13, 1 skipped | ? | ? | none | ? |
| 22.5.1--define-expansion_12 · 10/10 | ? | ? | `[ERR:PP5210] 19: Macro instantiation omits argument 3 (c) for "MACRO1", 17:9: No default value for argument 3 (c) in macro definition.` • `[SNT:PA5508] 19: Syntax error: extraneous input '`' expecting {';', 'default', 'module', 'endmodule', 'extern', 'macromodule', 'interface', 'program', 'virtual', 'class', 'timeunit', 'timeprecision', 'checker', 'type', 'input', 'output', 'inout', 'ref', 'clocking', 'defparam', 'bind', 'const', 'function', 'static', 'constraint', 'if', 'automatic', 'localparam', 'parameter', 'specparam', 'import', 'genvar', 'typedef', 'enum', 'struct', 'union', 'string', 'chandle', 'event', '[', 'byte', 'shortint', 'int', 'longint', 'integer', 'time', 'bit', 'logic', 'reg', 'shortreal', 'real', 'realtime', 'supply0', 'supply1', 'tri', 'triand', 'trior', 'tri0', 'tri1', 'wire', 'uwire', 'wand', 'wor', 'trireg', 'signed', 'unsigned', 'interconnect', 'var', '$', 'export', DOLLAR_UNIT, '(*', 'assert', 'property', 'assume', 'cover', 'not', 'or', 'and', 'sequence', 'covergroup', 'pulldown', 'pullup', 'cmos', 'rcmos', 'bufif0', 'bufif1', 'notif0', 'notif1', 'nmos', 'pmos', 'rnmos', 'rpmos', 'nand', 'nor', 'xor', 'xnor', 'buf', 'tranif0', 'tranif1', 'rtranif1', 'rtranif0', 'tran', 'rtran', 'generate', 'case', 'for', 'global', 'initial', 'assign', 'alias', 'always', 'always_comb', 'always_latch', 'always_ff', 'restrict', 'let', 'this', DOLLAR_ROOT, 'randomize', 'final', 'task', 'specify', 'sample', 'nettype', ESCAPED_IDENTIFIER, SIMPLE_IDENTIFIER, '`pragma', HLC_MACRO_NOT_DEFINED},` • `[SNT:PA5508] 19:1: Syntax error: no viable alternative at input 'MACRO1',` | ? |
| 22.5.1--define-expansion_13 · 12/13, 1 skipped | ? | ? | none | ? |
| 22.5.1--define-expansion_14 · 13/14, 1 skipped | ? | ? | none | ? |
| 22.5.1--define-expansion_15 · 13/14, 1 skipped | ? | ? | none | ? |
| 22.5.1--define-expansion_16 · 13/14, 1 skipped | ? | ? | none | ? |
| 22.5.1--define-expansion_17 · 13/14, 1 skipped | ? | ? | none | ? |
| 22.5.1--define-expansion_18 · 9/9 | ? | ? | `[ERR:PP5211] 19:1: Macro instantiation omits parenthesis for "MACRO3", 17:9: macro definition has arguments.` | ? |
| 22.5.1--define-expansion_19 · 11/12, 1 skipped | ? | ? | none | ? |
| 22.5.1--define-expansion_2 · 10/11, 1 skipped | ? | ? | none | ? |
| 22.5.1--define-expansion_20 · 15/15 | ? | ? | none | ? |
| 22.5.1--define-expansion_21 · 9/9 | ? | ? | `[ERR:PP5217] 19:43: Illegal unterminated string: >>");` | ? |
| 22.5.1--define-expansion_22 · 6/6 | ? | ? | none | ? |
| 22.5.1--define-expansion_23 · 6/6 | ? | ? | `[ERR:PP5212] 17:9: Illegally redefining compiler directive "`define" as a macro name.` | ? |
| 22.5.1--define-expansion_24 · 18/19, 1 skipped | ? | ? | `[WRN:PP5214] 19:9: Unused macro argument "x".` | ? |
| 22.5.1--define-expansion_25 · 11/12, 1 skipped | ? | ? | none | ? |
| 22.5.1--define-expansion_26 · 11/12, 1 skipped | ? | ? | `[WRN:DV8514] 16:19: Failed to bind "clock_master",` • `[ERR:CP5828] 16:19: Undefined variable "clock_master",` | ? |
| 22.5.1--define-expansion_3 · 10/11, 1 skipped | ? | ? | none | ? |
| 22.5.1--define-expansion_4 · 10/11, 1 skipped | ? | ? | none | ? |
| 22.5.1--define-expansion_5 · 10/11, 1 skipped | ? | ? | none | ? |
| 22.5.1--define-expansion_6 · 10/11, 1 skipped | ? | ? | `[ERR:PP5210] 19: Macro instantiation omits argument 2 (y) for "D", 17:9: No default value for argument 2 (y) in macro definition.` • `[SNT:PA5508] 19: Syntax error: extraneous input '`' expecting {';', 'default', 'module', 'endmodule', 'extern', 'macromodule', 'interface', 'program', 'virtual', 'class', 'timeunit', 'timeprecision', 'checker', 'type', 'input', 'output', 'inout', 'ref', 'clocking', 'defparam', 'bind', 'const', 'function', 'static', 'constraint', 'if', 'automatic', 'localparam', 'parameter', 'specparam', 'import', 'genvar', 'typedef', 'enum', 'struct', 'union', 'string', 'chandle', 'event', '[', 'byte', 'shortint', 'int', 'longint', 'integer', 'time', 'bit', 'logic', 'reg', 'shortreal', 'real', 'realtime', 'supply0', 'supply1', 'tri', 'triand', 'trior', 'tri0', 'tri1', 'wire', 'uwire', 'wand', 'wor', 'trireg', 'signed', 'unsigned', 'interconnect', 'var', '$', 'export', DOLLAR_UNIT, '(*', 'assert', 'property', 'assume', 'cover', 'not', 'or', 'and', 'sequence', 'covergroup', 'pulldown', 'pullup', 'cmos', 'rcmos', 'bufif0', 'bufif1', 'notif0', 'notif1', 'nmos', 'pmos', 'rnmos', 'rpmos', 'nand', 'nor', 'xor', 'xnor', 'buf', 'tranif0', 'tranif1', 'rtranif1', 'rtranif0', 'tran', 'rtran', 'generate', 'case', 'for', 'global', 'initial', 'assign', 'alias', 'always', 'always_comb', 'always_latch', 'always_ff', 'restrict', 'let', 'this', DOLLAR_ROOT, 'randomize', 'final', 'task', 'specify', 'sample', 'nettype', ESCAPED_IDENTIFIER, SIMPLE_IDENTIFIER, '`pragma', HLC_MACRO_NOT_DEFINED},` • `[SNT:PA5508] 19:1: Syntax error: no viable alternative at input 'D',` | ? |
| 22.5.1--define-expansion_7 · 5/6, 1 skipped | ? | ? | `[ERR:PP5210] 18: Macro instantiation omits argument 2 (y) for "D", 17:9: No default value for argument 2 (y) in macro definition.` • `[SNT:PA5508] 18:2: Syntax error: mismatched input '(' expecting <EOF>,` | ? |
| 22.5.1--define-expansion_8 · 6/6 | ? | ? | `[ERR:PP5208] 18: Too many arguments (3) for macro "D", 17:9: macro definition takes 2.` • `[SNT:PA5508] 18:2: Syntax error: mismatched input '(' expecting <EOF>,` | ? |
| 22.5.1--define-expansion_9 · 12/13, 1 skipped | ? | ? | none | ? |
| 22.5.1--define_and_resetall · 12/12 | ? | ? | none | ? |
| 22.5.1--include-define-expansion · 7/7 | ? | ? | none | ? |
| reserved_macro_name · 3/3 | ? | ? | `[ERR:PP5212] 20:9: Illegally redefining compiler directive "`timescale" as a macro name.` • `[ERR:PP5212] 21:9: Illegally redefining compiler directive "`__LINE__" as a macro name.` • `[ERR:PP5212] 22:9: Illegally redefining compiler directive "`include" as a macro name.` | ? |
| 22.5.2--undef-basic · 7/7 | ? | ? | none | ? |
| 22.5.2--undef-nonexisting · 9/9 | ? | ? | `[WRN:PP5204] 16:8: Undefining an unknown macro "FOO".` • `[WRN:PP5204] 17:8: Undefining an unknown macro "BAR".` | ? |
| 22.5.3--undefineall-and-redefine · 9/9 | ? | ? | none | ? |
| 22.5.3--undefineall-basic · 5/5 | ? | ? | none | ? |
| 22.6--ifdef-behavioral · 9/9 | ? | ? | none | ? |
| 22.6--ifdef-chained-nested · 8/8 | ? | ? | none | ? |
| 22.6--ifdef-nested · 11/11 | ? | ? | none | ? |
| illegal_elseif · 1/1 | ? | ? | `[ERR:PP5225] 23:1: Illegal directive `elseif, correct directive is `elsif.` | ? |
| 22.7--timescale-basic-1 · 4/4 | ? | ? | none | ? |
| 22.7--timescale-basic-2 · 4/4 | ? | ? | none | ? |
| 22.7--timescale-basic-3 · 6/6 | ? | ? | `[ERR:PA5512] 17:1: Invalid timescale value: 9ns, legal values: 1, 10, 100.` | ? |
| 22.7--timescale-basic-4 · 6/6 | ? | ? | `[ERR:PA5513] 17:1: Timescale precision less precise than timeunit.` | ? |
| 22.7--timescale-module · 18/18 | ? | ? | none | ? |
| 22.7--timescale-reset · 6/6 | ? | ? | none | ? |
| 22.8--default_nettype · 4/4 | ? | ? | none | ? |
| 22.8--default_nettype-redefinition · 14/14 | ? | ? | none | ? |
| 22.9--unconnected_drive-basic · 5/5 | ? | ? | none | ? |
| 22.9--unconnected_drive-basic-2 · 4/4 | ? | ? | none | ? |
| 22.9--unconnected_drive-invalid-1 · 5/5 | ? | ? | `[SNT:PP5207] 17:18: Syntax error: mismatched input '\n' expecting SPACES,` • `[SNT:PA5508] 18: Syntax error: missing {'pull0', 'pull1', SIMPLE_IDENTIFIER} at '`nounconnected_drive',` | ? |
| 22.9--unconnected_drive-invalid-2 · 6/6 | ? | ? | `[ERR:PA5511] 17: Illegal unconnected_drive value: pull2.` | ? |
| 22.9--unconnected_drive-invalid-3 · 6/6 | ? | ? | `[SNT:PP5207] 18:21: Syntax error: extraneous input 'pull0' expecting {SPACES, CR},` | ? |
| 22.10--celldefine-basic-1 · 5/5 | ? | ? | none | ? |
| 22.10--celldefine-basic-2 · 4/4 | ? | ? | none | ? |
| 22.10--celldefine-invalid · 5/5 | ? | ? | `[SNT:PP5207] 8:12: Syntax error: extraneous input 'foo' expecting {SPACES, CR},` | ? |
| 22.11--pragma-basic · 13/13 | ? | ? | none | ? |
| 22.11--pragma-complex · 14/14 | ? | ? | none | ? |
| 22.11--pragma-invalid · 5/5 | ? | ? | `[SNT:PP5207] 17:7: Syntax error: mismatched input '\n' expecting SPACES,` • `[SNT:PA5508] 18: Syntax error: missing SIMPLE_IDENTIFIER at '<EOF>'.` | ? |
| 22.11--pragma-nested · 16/16 | ? | ? | none | ? |
| 22.11--pragma-number · 12/12 | ? | ? | none | ? |
| 22.11--pragma-number-multi · 12/12 | ? | ? | none | ? |
| illegal_protect_pragma · 2/2 | ? | ? | `[ERR:PP5232] 24:1: Illegal protect pragma: protect end_protected.` • `[ERR:PP5232] 26:1: Illegal protect pragma: protect begin.` | ? |
| 22.12--line-basic · 8/8 | ? | ? | none | ? |
| 22.12--line-complex · 11/11 | ? | ? | none | ? |
| 22.12--line-illegal-1 · 6/6 | ? | ? | `[ERR:PP5228] 17:20: Illegal type value for `line directive: 3, legal values are 0, 1, 2.` | ? |
| 22.12--line-illegal-2 · 5/5 | ? | ? | `[SNT:PP5207] 17:8: Syntax error: mismatched input 'somefile' expecting {MACRO_IDENTIFIER, MACRO_ESCAPED_IDENTIFIER, QUOTED_STRING},` • `[SNT:PA5508] 17:9: Syntax error: no viable alternative at input 'somefile 2',` | ? |
| 22.12--line-illegal-3 · 5/5 | ? | ? | `[SNT:PP5207] 17:6: Syntax error: extraneous input '-' expecting {MACRO_IDENTIFIER, MACRO_ESCAPED_IDENTIFIER, INTEGRAL_NUMBER},` • `[ERR:PP5228] 17:22: Illegal type value for `line directive: 3, legal values are 0, 1, 2.` | ? |
| 22.12--line-illegal-4 · 5/5 | ? | ? | `[SNT:PP5207] 17:18: Syntax error: mismatched input '\n' expecting SPACES,` | ? |
| 22.12--line-illegal-5 · 5/5 | ? | ? | `[SNT:PP5207] 17:7: Syntax error: mismatched input '\n' expecting SPACES,` | ? |
