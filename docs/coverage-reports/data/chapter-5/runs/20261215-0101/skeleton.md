| Program · cases | Asserts, in line with the LRM | Asserts against or differently from the LRM | HLC messages in the run log | Known issues |
|---|---|---|---|---|
| 5.4--coments · 4/4 | ? | ? | none | ? |
| 5.6--identifiers · 12/12 | ? | ? | none | ? |
| 5.6--wrong-identifiers · 1/1 | ? | ? | `[SNT:PA5508] 17:6: Syntax error: extraneous input '$' expecting {'this', 'randomize', 'sample', ESCAPED_IDENTIFIER, SIMPLE_IDENTIFIER},` • `[SNT:PA5508] 18:6: Syntax error: extraneous input '0' expecting {'this', 'randomize', 'sample', ESCAPED_IDENTIFIER, SIMPLE_IDENTIFIER},` | ? |
| 5.6.1--escaped-identifiers · 9/9 | ? | ? | none | ? |
| 5.6.1--nonescaped-access · 11/11 | ? | ? | none | ? |
| 5.6.3--system-functions · 6/6 | ? | ? | none | ? |
| 5.6.4--compiler-directives-begin-keywords · 5/5 | ? | ? | none | ? |
| 5.6.4--compiler-directives-celldefine · 7/7 | ? | ? | none | ? |
| 5.6.4--compiler-directives-debug · 8/8 | ? | ? | none | ? |
| 5.6.4--compiler-directives-debug-line · 3/3 | ? | ? | none | ? |
| 5.6.4--compiler-directives-default-nettype · 6/6 | ? | ? | none | ? |
| 5.6.4--compiler-directives-define · 11/11 | ? | ? | none | ? |
| 5.6.4--compiler-directives-include · 5/5 | ? | ? | `[ERR:PP5202] 16:1: Cannot open include file "/dev/null".` | ? |
| 5.6.4--compiler-directives-pragma · 6/6 | ? | ? | none | ? |
| 5.6.4--compiler-directives-preprocessor-macro_0 · 3/3 | ? | ? | `[SNT:PA5508] 20:16: Syntax error: no viable alternative at input 'TEST_VAR parsed not',` | ? |
| 5.6.4--compiler-directives-preprocessor-macro_1 · 1/1 | ? | ? | `[ERR:PP5203] 18: Unknown macro "VAR_1".` • `[ERR:PP5203] 18: Unknown macro "VAR_2".` • `[SNT:PA5508] 18:8: Syntax error: no viable alternative at input '= HLC_MACRO_NOT_DEFINED:VAR_1!!!',` • `[SNT:PA5508] 18:39: Syntax error: extraneous input '+' expecting {';', 'default', 'module', 'endmodule', 'extern', 'macromodule', 'interface', 'program', 'virtual', 'class', 'timeunit', 'timeprecision', 'checker', 'type', 'input', 'output', 'inout', 'ref', 'clocking', 'defparam', 'bind', 'const', 'function', 'static', 'constraint', 'if', 'automatic', 'localparam', 'parameter', 'specparam', 'import', 'genvar', 'typedef', 'enum', 'struct', 'union', 'string', 'chandle', 'event', '[', 'byte', 'shortint', 'int', 'longint', 'integer', 'time', 'bit', 'logic', 'reg', 'shortreal', 'real', 'realtime', 'supply0', 'supply1', 'tri', 'triand', 'trior', 'tri0', 'tri1', 'wire', 'uwire', 'wand', 'wor', 'trireg', 'signed', 'unsigned', 'interconnect', 'var', '$', 'export', DOLLAR_UNIT, '(*', 'assert', 'property', 'assume', 'cover', 'not', 'or', 'and', 'sequence', 'covergroup', 'pulldown', 'pullup', 'cmos', 'rcmos', 'bufif0', 'bufif1', 'notif0', 'notif1', 'nmos', 'pmos', 'rnmos', 'rpmos', 'nand', 'nor', 'xor', 'xnor', 'buf', 'tranif0', 'tranif1', 'rtranif1', 'rtranif0', 'tran', 'rtran', 'generate', 'case', 'for', 'global', 'initial', 'assign', 'alias', 'always', 'always_comb', 'always_latch', 'always_ff', 'restrict', 'let', 'this', DOLLAR_ROOT, 'randomize', 'final', 'task', 'specify', 'sample', 'nettype', ESCAPED_IDENTIFIER, SIMPLE_IDENTIFIER, '`pragma', HLC_MACRO_NOT_DEFINED},` | ? |
| 5.6.4--compiler-directives-resetall · 3/3 | ? | ? | none | ? |
| 5.6.4--compiler-directives-timescale · 6/6 | ? | ? | none | ? |
| 5.6.4--compiler-directives-unconnected-drive · 3/3 | ? | ? | none | ? |
| 5.7.1--integers-left-padding · 19/19 | ? | ? | none | ? |
| 5.7.1--integers-left-padding-bit · 18/18 | ? | ? | none | ? |
| 5.7.1--integers-signed · 19/19 | ? | ? | `[NTE:PP5229] 23:35: Non ASCII character detected, replaced by space.` | ? |
| 5.7.1--integers-signed-illegal · 1/1 | ? | ? | `[SNT:PA5508] 20:9: Syntax error: no viable alternative at input '8'',` • `[SNT:PA5508] 21:2: Syntax error: extraneous input 'end' expecting {';', 'default', 'module', 'endmodule', 'extern', 'macromodule', 'interface', 'program', 'virtual', 'class', 'timeunit', 'timeprecision', 'checker', 'type', 'input', 'output', 'inout', 'ref', 'clocking', 'defparam', 'bind', 'const', 'function', 'static', 'constraint', 'if', 'automatic', 'localparam', 'parameter', 'specparam', 'import', 'genvar', 'typedef', 'enum', 'struct', 'union', 'string', 'chandle', 'event', '[', 'byte', 'shortint', 'int', 'longint', 'integer', 'time', 'bit', 'logic', 'reg', 'shortreal', 'real', 'realtime', 'supply0', 'supply1', 'tri', 'triand', 'trior', 'tri0', 'tri1', 'wire', 'uwire', 'wand', 'wor', 'trireg', 'signed', 'unsigned', 'interconnect', 'var', '$', 'export', DOLLAR_UNIT, '(*', 'assert', 'property', 'assume', 'cover', 'not', 'or', 'and', 'sequence', 'covergroup', 'pulldown', 'pullup', 'cmos', 'rcmos', 'bufif0', 'bufif1', 'notif0', 'notif1', 'nmos', 'pmos', 'rnmos', 'rpmos', 'nand', 'nor', 'xor', 'xnor', 'buf', 'tranif0', 'tranif1', 'rtranif1', 'rtranif0', 'tran', 'rtran', 'generate', 'case', 'for', 'global', 'initial', 'assign', 'alias', 'always', 'always_comb', 'always_latch', 'always_ff', 'restrict', 'let', 'this', DOLLAR_ROOT, 'randomize', 'final', 'task', 'specify', 'sample', 'nettype', ESCAPED_IDENTIFIER, SIMPLE_IDENTIFIER, '`pragma', HLC_MACRO_NOT_DEFINED},` | ? |
| 5.7.1--integers-sized · 21/21 | ? | ? | none | ? |
| 5.7.1--integers-token · 7/7 | ? | ? | none | ? |
| 5.7.1--integers-underscores · 18/18 | ? | ? | none | ? |
| 5.7.1--integers-unsized · 18/18 | ? | ? | none | ? |
| 5.7.1--integers-unsized-illegal · 8/9, 1 skipped | ? | ? | none | ? |
| 5.7.2-real-constants · 20/20 | ? | ? | none | ? |
| 5.7.2-real-constants-illegal · 1/1 | ? | ? | `[SNT:PA5508] 20:8: Syntax error: no viable alternative at input 'a = .',` • `[SNT:PA5508] 21:9: Syntax error: extraneous input '.' expecting ';',` • `[SNT:PA5508] 22:9: Syntax error: mismatched input '.' expecting ';',` • `[SNT:PA5508] 23:8: Syntax error: no viable alternative at input 'a = .',` • `[WRN:DV8514] 22:11: Failed to bind "E3".` • `[ERR:DL2516] 22:11: Model property "Begin/vpiStmt" has an invalid value of type "RefObj".` • `[ERR:CP5828] 22:11: Undefined variable "E3".` | ? |
| 5.7.2-real-token · 6/6 | ? | ? | none | ? |
| 5.8-time-literals · 11/18, 7 skipped | ? | ? | none | ? |
| 5.9-string-assignment · 20/20 | ? | ? | none | ? |
| 5.9-string-basics · 10/10 | ? | ? | none | ? |
| 5.9-string-broken-line · 10/10 | ? | ? | none | ? |
| 5.9-string-word-assignment · 23/23 | ? | ? | none | ? |
| 5.9.1-string-special-chars · 16/16 | ? | ? | none | ? |
| 5.10-structure-arrays · 14/14 | ? | ? | none | ? |
| 5.10-structure-arrays-illegal · 11/11 | ? | ? | `[ERR:CP5855] 24:8: Assignment pattern does not match the shape of ms.` | ? |
| 5.10-structure-replication · 15/15 | ? | ? | none | ? |
| 5.10-structures · 13/13 | ? | ? | none | ? |
| 5.11-arrays · 14/14 | ? | ? | none | ? |
| 5.11-arrays-key-index · 12/12 | ? | ? | none | ? |
| 5.11-arrays-replication · 13/13 | ? | ? | none | ? |
| 5.12-attributes-case · 15/15 | ? | ? | none | ? |
| 5.12-attributes-conditional · 14/14 | ? | ? | none | ? |
| 5.12-attributes-module · 10/10 | ? | ? | none | ? |
| 5.12-attributes-operator · 12/12 | ? | ? | none | ? |
| 5.12-attributes-variable · 7/7 | ? | ? | none | ? |
| 5.13-builtin-methods-arrays · 14/15, 1 skipped | ? | ? | `[WRN:DV8514] 10:40: Failed to bind "size".` • `[ERR:DV8504] 10:34: Null Actual: id:68, type:MethodFuncCall, name:size, relation:vpiHighConn.` | ? |
| 5.13-builtin-methods-strings · 13/13 | ? | ? | none | ? |
| duplicate_attribute · 1/1 | ? | ? | `[WRN:CP5856] 20:16: Duplicate attribute "keep",` | ? |
| escape_out_of_range · 1/1 | ? | ? | `[WRN:PP5230] 20:16: Escape sequence '\400' exceeds \377.` | ? |
| illegal_space_in_number · 3/3 | ? | ? | `[ERR:PA5518] 23:15: Illegal white space in numeric literal: 8' hFF.` • `[ERR:PA5518] 24:16: Illegal white space in numeric literal: 8 ' h FF.` • `[ERR:PA5518] 25:15: Illegal white space in numeric literal: 8's hFF.` • `[ERR:DL2510] 24:18: Unknown or undefined type "h".` • `[ERR:DL2510] 25:16: Unknown or undefined type "s".` | ? |
| keyword_as_identifier · 1/1 | ? | ? | `[SNT:PA5509] 20:8: Reserved keyword: module.` | ? |
| max_length_identifier · 1/1 | ? | ? | `[ERR:PA5505] 20: Indentifier exceeds max length "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa".` | ? |
