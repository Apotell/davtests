import os, subprocess, sys
EV = 'D:/Apotelle/davtests/out/coverage-report'
COV = ['python', 'C:/Users/pmjan/.claude/skills/lrm-coverage-report/scripts/cov.py', '-e', EV]
R = {}
X = {}  # extra files per repro
R['r01_same_line_after_directive'] = r'''`timescale 1ns / 1ps module m1; wire a; endmodule
`default_nettype wire module m2; wire b; endmodule
`resetall module m3; wire c; endmodule
'''
R['r02_directive_inside_directive'] = r'''`default_nettype `timescale 1ns / 1ns
module m;
  wire a;
endmodule
'''
R['r03_resetall_state'] = r'''`default_nettype tri
`unconnected_drive pull1
`celldefine
module m0(input x);        // 4 control: tagged by the three directives
endmodule
`resetall
module m1(input x);        // 7 default state after `resetall
endmodule
'''
R['r04_include_in_module'] = r'''module m;
  `include "inc_decl.svh"
  wire b;
endmodule
'''
X['r04_include_in_module'] = {'inc_decl.svh': 'wire a;\n'}
R['r05_include_depth16'] = r'''`include "f1.svh"
module m;
  wire a;
endmodule
'''
X['r05_include_depth16'] = {('f%d.svh' % i): ('`include "f%d.svh"\n' % (i + 1) if i < 16 else 'typedef int last_level_reached;\n') for i in range(1, 17)}
R['r06_include_absolute'] = r'''`include "@ABS@/inc_abs.svh"
module m;
  wire a;
endmodule
'''
X['r06_include_absolute'] = {'inc_abs.svh': 'typedef int t_quoted;\n'}
R['r07_macro_multiline'] = r'''`define ADD(a, b) \
  ((a) + \
   (b))
module m;
  localparam int P = `ADD(1, 2);
endmodule
'''
R['r08_macro_comment'] = r'''`define C 7 // trailing comment
`define D 8 /* block comment */
module m;
  localparam int P = `C;
  localparam int Q = `D + 1;
endmodule
'''
R['r09_macro_space_paren'] = r'''`define F (3)
module m;
  localparam int P = `F + 1;
endmodule
'''
R['r10_macro_recursive'] = r'''`define A 1 + `A
module m;
  localparam int P = `A;
endmodule
'''
R['r11_macro_arg_commas'] = r'''`define ONE(a) a
module m;
  function automatic int add(int x, int y);
    return x + y;
  endfunction
  localparam int P = `ONE(1 + 2);
  localparam int Q = `ONE(add(1, 2));
  localparam logic [7:0] B = `ONE({4'd1, 4'd2});
  localparam string S = `ONE("x,y");
endmodule
'''
R['r12_macro_nested_timing'] = r'''`define INNER 1
`define OUTER `INNER
`undef INNER
`define INNER 2
module m;
  localparam int P = `OUTER;
endmodule
'''
R['r13_macro_directive_in_text'] = r'''`define SETUP `define Z 9
module m;
  `SETUP
  localparam int P = `Z;
endmodule
'''
R['r14_macro_escaped_name'] = r'''`define \esc_mac 5
`define plain 6
module m;
  localparam int P = `\esc_mac ;
  localparam int Q = `plain;
endmodule
'''
R['r15_macro_reuse_identifier'] = r'''module m;
  wire data;
`define data 5
  localparam int P = `data;
  wire q = data;
endmodule
'''
R['r16_ifdef_expression'] = r'''`define A
`define B
module m;
`ifdef (A && B)
  wire both;
`endif
`ifdef (A && !B)
  wire only_a;
`endif
`ifdef (A -> B)
  wire implies;
`endif
`ifndef (A || C)
  wire neither;
`endif
`ifdef A
  wire plain;
`endif
endmodule
'''
R['r17_ifdef_missing_endif'] = r'''module m;
`ifdef A
  wire w;
endmodule
'''
R['r18_else_without_ifdef'] = r'''module m;
`else
  wire w;
endmodule
'''
R['r19_endif_without_ifdef'] = r'''module m;
  wire w;
`endif
endmodule
'''
R['r20_elsif_after_else'] = r'''`define A
module m;
`ifdef A
  wire a;
`else
  wire b;
`elsif B
  wire c;
`endif
endmodule
'''
R['r21_ignored_block_string'] = r'''module m;
`ifdef NEVER
  string s = "unterminated;
`endif
  wire w;
endmodule
'''
R['r22_ifdef_hidden_directives'] = r'''module m;
`ifdef NEVER
  // `endif
  wire hidden1;
  /* `else */
  wire hidden2;
`else
  wire taken;
`endif
endmodule
'''
R['r23_timescale_in_module'] = r'''module m;
`timescale 1ns / 1ps
  wire a;
endmodule
'''
R['r24_timescale_one_value'] = r'''`timescale 1ns
module m;
  wire a;
endmodule
'''
R['r25_nettype_none'] = r'''module m0;
  wire a;
  assign c = a;              // 3 control: c is an implicit wire
endmodule
`default_nettype none
module sub(input p);
endmodule
module m;
  wire a, b;
  assign b = a;              // 10 control: both nets declared
  assign c = a;              // 11 illegal: c is not declared
  sub u1(.p(d));             // 12 illegal: d is not declared
endmodule
'''
R['r26_nettype_bad_value'] = r'''`default_nettype foo
module m;
  wire a;
endmodule
'''
R['r27_nettype_in_module'] = r'''module m;
`default_nettype none
  wire a;
endmodule
'''
R['r28_unconnected_in_module'] = r'''module m(input x);
`unconnected_drive pull1
  wire a;
endmodule
'''
R['r29_module_directive_state'] = r'''`default_nettype tri
`unconnected_drive pull1
`celldefine
module a(input x);         // 4 tri, pull1, cell
endmodule
`default_nettype none
`unconnected_drive pull0
`endcelldefine
module b(input x);         // 9 none, pull0, not a cell
endmodule
`nounconnected_drive
module c(input x);         // 12 nounconnected_drive: default drive
endmodule
'''
R['r30_pragma_reset'] = r'''`pragma reset foo
`pragma resetall
`pragma unknown_name x, y = 3
module m;
  wire a;
endmodule
'''
R['r31_line_zero'] = r'''`line 0 "f.sv" 1
module m;
  wire a;
endmodule
'''
R['r32_line_comment'] = r'''`line 5 "f.sv" 1 // a comment is not allowed here
module m;
  wire a;
endmodule
'''
R['r33_file_line'] = r'''module m;
  localparam int L1 = `__LINE__;
`line 50 "foo.sv" 1
  localparam int L2 = `__LINE__;
  localparam string F = `__FILE__;
endmodule
'''
R['r34_keywords_1364_logic'] = r'''`begin_keywords "1364-2001"
module m2;
  reg [63:0] logic;
endmodule
`end_keywords
'''
R['r35_keywords_1800_2005_logic'] = r'''`begin_keywords "1800-2005"
module m2;
  reg [63:0] logic;
endmodule
`end_keywords
'''
R['r36_keywords_unknown_version'] = r'''`begin_keywords "9999-2099"
module m;
  wire a;
endmodule
`end_keywords
'''
R['r37_keywords_1364_interface'] = r'''`begin_keywords "1364-2005"
interface if2;
endinterface
`end_keywords
'''
R['r38_end_keywords_without_begin'] = r'''module m;
  wire a;
endmodule
`end_keywords
'''
R['r39_begin_keywords_without_end'] = r'''`begin_keywords "1800-2017"
module m;
  wire a;
endmodule
'''
R['r40_begin_keywords_in_module'] = r'''module m;
`begin_keywords "1800-2017"
  wire a;
`end_keywords
endmodule
'''
R['r41_keywords_nested'] = r'''`begin_keywords "1800-2017"
`begin_keywords "1364-2001"
module a;
  reg [3:0] logic;           // 4 legal in 1364-2001
endmodule
`end_keywords
module b;
  logic [3:0] x;             // 8 legal again in 1800-2023
endmodule
`end_keywords
'''
R['r42_keywords_resetall'] = r'''`begin_keywords "1364-2001"
`resetall
module a;
  reg [3:0] logic;           // 4 still 1364-2001: legal
endmodule
`end_keywords
'''
R['r43_ifdef_parenthesized'] = r'''`define A
module m;
`ifdef (A)
  wire w;
`endif
endmodule
'''
vs = ['1800-2023','1800-2017','1800-2012','1800-2009','1800-2005','1364-2005','1364-2001','1364-2001-noconfig','1364-1995']
R['r44_keywords_versions'] = ''.join('`begin_keywords "%s"\nmodule m%d;\nendmodule\n`end_keywords\n' % (v, i) for i, v in enumerate(vs))
R['r45_include_absolute_backslash'] = r'''`include "@ABSB@\inc_abs.svh"
module m;
  wire a;
endmodule
'''
X['r45_include_absolute_backslash'] = {'inc_abs.svh': 'typedef int t_abs;\n'}
R['r46_macro_in_string'] = r'''`define NUM 5
module m;
  initial begin
    $display("`NUM");                  // 5 plain text after the backtick
    $display(":assert:(`NUM == 5)");   // 6 same text inside parentheses
    $display("%d", `NUM);              // 7 control: outside a string
  end
endmodule
'''
R['r47_include_two_one_line'] = r'''`include "empty.svh" `include "empty.svh"
module m;
  wire a;
endmodule
'''
X['r47_include_two_one_line'] = {'empty.svh': '// nothing\n'}
R['r48_include_then_code'] = r'''`include "empty.svh" module m; wire a; endmodule
'''
X['r48_include_then_code'] = {'empty.svh': '// nothing\n'}
R['r49_undef_effect'] = r'''`define A 1
module m;
  localparam int P = `A;     // 3 control: A is defined
`undef A
  localparam int Q = `A;     // 5 illegal: A is undefined
endmodule
'''
R['r50_undefineall_effect'] = r'''`define A 1
`define B 2
module m;
  localparam int P = `A;     // 4 control: A is defined
`undefineall
  localparam int Q = `B;     // 6 illegal: B is undefined
endmodule
'''
only = sys.argv[1:]
for rid, src in R.items():
    if only and rid not in only:
        continue
    d = f'{EV}/chapter-22/repro/{rid}'
    if not os.path.isdir(d):
        subprocess.run(COV + ['repro', '-c', '22', 'new', rid], check=True, stdout=subprocess.DEVNULL)
    src = src.replace('@ABS@', d.replace('\\', '/')).replace('@ABSB@', d.replace('/', '\\'))
    with open(f'{d}/{rid}.sv', 'w', newline='\n') as fh:
        fh.write(src)
    for fn, body in X.get(rid, {}).items():
        with open(f'{d}/{fn}', 'w', newline='\n') as fh:
            fh.write(body)
print(len(R), 'repros written')
