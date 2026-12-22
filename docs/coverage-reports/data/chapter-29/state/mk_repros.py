import os, subprocess, sys
EV = 'D:/Apotelle/davtests/out/coverage-report'
COV = ['python', 'C:/Users/pmjan/.claude/skills/lrm-coverage-report/scripts/cov.py', '-e', EV]
R = {}
CTRL = '''primitive ctl (o, a, b);   // control: legal combinational UDP
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
'''
def add(rid, src): R['r%02d_%s' % (len(R)+1, rid.split('_',1)[1])] = src

add('r01_output_count', CTRL + '''primitive two_out (o1, o2, a);   // ILLEGAL: two outputs
  output o1;
  output o2;
  input a;
  table
    0 : 0;
  endtable
endprimitive
''')
add('r02_output_list', CTRL + '''primitive out_list (output o1, o2, input a);   // ILLEGAL: two outputs in one declaration
  table
    0 : 0;
  endtable
endprimitive
''')
add('r03_output_not_first', CTRL + '''primitive out_last (a, b, o);   // ILLEGAL: the output is not the first port
  input a, b;
  output o;
  table
    0 0 : 0;
  endtable
endprimitive
''')
add('r04_inout_port', CTRL + '''primitive io_port (io, a);   // ILLEGAL: inout port
  inout io;
  input a;
  table
    0 : 0;
  endtable
endprimitive
''')
add('r05_vector_input', CTRL + '''primitive vec_in (o, a);   // ILLEGAL: vector input
  output o;
  input [3:0] a;
  table
    0 : 0;
  endtable
endprimitive
''')
add('r05_vector_output', CTRL + '''primitive vec_out (o, a);   // ILLEGAL: vector output
  output [1:0] o;
  input a;
  table
    0 : 0;
  endtable
endprimitive
''')
add('r06_in_module', CTRL + '''module top;
  primitive in_mod (o, a);   // ILLEGAL: UDP between module and endmodule
    output o;
    input a;
    table
      0 : 0;
    endtable
  endprimitive
endmodule
''')
add('r07_in_program', '''program prg;
  primitive in_prg (o, a);   // ILLEGAL: UDP between program and endprogram
    output o;
    input a;
    table
      0 : 0;
    endtable
  endprimitive
endprogram
''')
add('r08_in_interface', '''interface ifc;
  primitive in_ifc (o, a);   // ILLEGAL: UDP between interface and endinterface
    output o;
    input a;
    table
      0 : 0;
    endtable
  endprimitive
endinterface
''')
add('r09_in_package', '''package pkg;
  primitive in_pkg (o, a);   // ILLEGAL: UDP in a package
    output o;
    input a;
    table
      0 : 0;
    endtable
  endprimitive
endpackage
''')
add('r10_order_and_forms', '''module top;
  logic a, b, y1, y2, y3;
  use_first u1 (y1, a, b);   // CONTROL: instance before the definition
  ansi_form u2 (y2, a, b);
  star_form u3 (y3, a, b);
endmodule
primitive use_first (o, a, b);   // CONTROL: non-ANSI form, after the instance
  output o;
  input a, b;
  table
    0 0 : 0;
  endtable
endprimitive : use_first
(* keep *) primitive ansi_form (output o, input a, b);   // CONTROL: ANSI form with an attribute
  table
    1 1 : 1;
  endtable
endprimitive
primitive star_form (.*);   // CONTROL: Syntax 29-1 form with (.*)
  output o;
  input a, b;
  table
    1 1 : 1;
  endtable
endprimitive
''')
add('r10_extern_ansi', CTRL + '''extern primitive ext_ansi (output o, input a);   // CONTROL: extern ANSI declaration, legal in Syntax 29-1
''')
add('r10_extern_nonansi', CTRL + '''extern primitive ext_form (o, a);   // legal in Syntax 29-1: extern, non-ANSI header
''')
add('r11_missing_endprimitive', CTRL + '''primitive no_end (o, a);   // ILLEGAL: endprimitive is missing
  output o;
  input a;
  table
    0 : 0;
  endtable
module m;
endmodule
''')
add('r12_missing_ports', CTRL + '''primitive no_input (o);   // ILLEGAL: no input port, no input declaration
  output o;
  table
    : 0;
  endtable
endprimitive
''')
add('r13_missing_declaration', CTRL + '''primitive no_decl (o, a, b);   // ILLEGAL: port b has no declaration
  output o;
  input a;
  table
    0 0 : 0;
  endtable
endprimitive
primitive no_out_decl (o, a);   // ILLEGAL: the output has no declaration
  input a;
  table
    0 : 0;
  endtable
endprimitive
''')
add('r14_reg_rules', '''primitive seq_noreg (q, clk, d);   // ILLEGAL: sequential UDP without a reg declaration
  output q;
  input clk, d;
  table
    (01) 0 : ? : 0;
    (01) 1 : ? : 1;
  endtable
endprimitive
primitive comb_reg (o, a, b);   // ILLEGAL: combinational UDP with a reg declaration
  output o;
  reg o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
primitive comb_ansi_reg (output reg o, input a, b);   // ILLEGAL: combinational UDP, output reg in the header
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
primitive seq_ok1 (q, clk, d);   // CONTROL: sequential, reg declared apart
  output q;
  reg q;
  input clk, d;
  table
    (01) 0 : ? : 0;
    (01) 1 : ? : 1;
  endtable
endprimitive
primitive seq_ok2 (output reg q, input clk, d);   // CONTROL: sequential, reg in the header
  table
    (01) 0 : ? : 0;
    (01) 1 : ? : 1;
  endtable
endprimitive
primitive seq_ok3 (output reg q = 1'b0, input clk, d);   // CONTROL: reg with a value in the header
  table
    (01) 0 : ? : 0;
    (01) 1 : ? : 1;
  endtable
endprimitive
''')
add('r15_input_limits', '''primitive comb10 (o, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9);   // CONTROL: 10 inputs, combinational
  output o;
  input a0, a1, a2, a3, a4, a5, a6, a7, a8, a9;
  table
    0 0 0 0 0 0 0 0 0 0 : 0;
    1 1 1 1 1 1 1 1 1 1 : 1;
  endtable
endprimitive
primitive seq9 (q, a0, a1, a2, a3, a4, a5, a6, a7, a8);   // CONTROL: 9 inputs, sequential
  output q;
  reg q;
  input a0, a1, a2, a3, a4, a5, a6, a7, a8;
  table
    0 0 0 0 0 0 0 0 0 : ? : 0;
    1 1 1 1 1 1 1 1 1 : ? : 1;
  endtable
endprimitive
module top;
  logic y, q, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9;
  comb10 c (y, a0, a1, a2, a3, a4, a5, a6, a7, a8, a9);
  seq9 s (q, a0, a1, a2, a3, a4, a5, a6, a7, a8);
endmodule
''')
# 256 UDPs
lines = []
for i in range(256):
    lines.append('primitive u%03d (o, a);\n  output o;\n  input a;\n  table\n    0 : 0;\n    1 : 1;\n  endtable\nendprimitive\n' % i)
lines.append('module top;\n  logic y, a;\n  u000 i0 (y, a);\n  u255 i1 (y, a);\nendmodule\n')
add('r16_256_udps', ''.join(lines))
add('r17_initial_output', '''primitive init_ok1 (q, s, r);   // CONTROL: initial 1'b1
  output q;
  reg q;
  input s, r;
  initial q = 1'b1;
  table
    1 0 : ? : 1;
    0 1 : ? : 0;
  endtable
endprimitive
primitive init_ok2 (output reg q, input s, r);   // CONTROL: initial 0 (decimal) and 1'bx forms
  initial q = 0;
  table
    1 0 : ? : 1;
    0 1 : ? : 0;
  endtable
endprimitive
primitive init_ok3 (output reg q, input s, r);   // CONTROL: initial 1'bX
  initial q = 1'bX;
  table
    1 0 : ? : 1;
    0 1 : ? : 0;
  endtable
endprimitive
primitive init_wide (output reg q, input s, r);   // initial value wider than one bit
  initial q = 2'b01;   // ILLEGAL: not a single-bit literal
  table
    1 0 : ? : 1;
  endtable
endprimitive
primitive init_z (output reg q, input s, r);
  initial q = 1'bz;   // ILLEGAL: z is not supported
  table
    1 0 : ? : 1;
  endtable
endprimitive
primitive init_num (output reg q, input s, r);
  initial q = 5;   // ILLEGAL: not 0 or 1
  table
    1 0 : ? : 1;
  endtable
endprimitive
''')
add('r18_initial_other', '''primitive init_nonout (q, s, r);
  output q;
  reg q;
  input s, r;
  reg x;
  initial x = 1'b1;   // ILLEGAL: assigns a reg that is not the output
  table
    1 0 : ? : 1;
  endtable
endprimitive
''')
add('r19_initial_block', '''primitive init_block (output reg q, input s, r);
  initial begin q = 1'b1; end   // ILLEGAL: a block statement
  table
    1 0 : ? : 1;
  endtable
endprimitive
''')
add('r20_initial_delay', '''primitive init_delay (output reg q, input s, r);
  initial #1 q = 1'b1;   // ILLEGAL: delays are not permitted
  table
    1 0 : ? : 1;
  endtable
endprimitive
''')
add('r21_initial_comb', '''primitive init_comb (o, a);
  output o;
  input a;
  initial o = 1'b1;   // ILLEGAL: combinational UDP with an initial statement
  table
    0 : 0;
    1 : 1;
  endtable
endprimitive
''')
add('r22_table_rows', CTRL + '''primitive row_z (o, a, b);
  output o;
  input a, b;
  table
    0 0 : 0;
    z 1 : 1;   // ILLEGAL: z in a table entry
  endtable
endprimitive
primitive row_zout (o, a, b);
  output o;
  input a, b;
  table
    0 0 : z;   // ILLEGAL: z in the output field
  endtable
endprimitive
primitive row_state_z (q, a, d);
  output q;
  reg q;
  input a, d;
  table
    1 0 : z : 0;   // ILLEGAL: z in the current state
  endtable
endprimitive
''')
ONE = '''primitive one_tr (q, clk, d);   // CONTROL: one transition per row
  output q;
  reg q;
  input clk, d;
  table
    (01) 0 : ? : 0;
    (01) 1 : ? : 1;
    r 0 : ? : -;
    ? (??) : ? : -;
  endtable
endprimitive
'''
add('r23_two_paren_transitions', ONE + '''primitive two_paren_transitions (q, clk, d);
  output q;
  reg q;
  input clk, d;
  table
    (01) (10) : 0 : 1;   // ILLEGAL: two transitions in one row (the LRM example)
  endtable
endprimitive
''')
add('r23_two_edge_symbols', ONE + '''primitive two_edge_symbols (q, clk, d);
  output q;
  reg q;
  input clk, d;
  table
    r f : 0 : 1;   // ILLEGAL: two edge symbols
  endtable
endprimitive
''')
add('r23_paren_and_edge_symbol', ONE + '''primitive paren_and_edge_symbol (q, clk, d);
  output q;
  reg q;
  input clk, d;
  table
    (01) r : 0 : 1;   // ILLEGAL: a transition and an edge symbol
  endtable
endprimitive
''')
add('r24_dash_in_combinational', CTRL + '''primitive dash_in_combinational (o, a);
  output o;
  input a;
  table
    0 : -;   // ILLEGAL: - is only for a sequential UDP
  endtable
endprimitive
''')
add('r24_query_in_output', CTRL + '''primitive query_in_output (o, a);
  output o;
  input a;
  table
    0 : ?;   // ILLEGAL: ? in the output field
  endtable
endprimitive
''')
add('r24_b_in_output', CTRL + '''primitive b_in_output (o, a);
  output o;
  input a;
  table
    0 : b;   // ILLEGAL: b in the output field
  endtable
endprimitive
''')
add('r24_edge_in_output', CTRL + '''primitive edge_in_output (o, a);
  output o;
  input a;
  table
    0 : r;   // ILLEGAL: an edge symbol in the output field
  endtable
endprimitive
''')
add('r24_transition_in_output', CTRL + '''primitive transition_in_output (o, a);
  output o;
  input a;
  table
    0 : (01);   // ILLEGAL: a transition in the output field
  endtable
endprimitive
''')
add('r25_transition_in_combinational', CTRL + '''primitive transition_in_combinational (o, a);
  output o;
  input a;
  table
    (01) : 1;   // ILLEGAL: a combinational UDP has no edge entries
  endtable
endprimitive
''')
add('r25_star_in_combinational', CTRL + '''primitive star_in_combinational (o, a);
  output o;
  input a;
  table
    * : 1;   // ILLEGAL: a combinational UDP has no edge entries
  endtable
endprimitive
''')
add('r26_symbol_cases', '''primitive sym_ok (q, clk, d);   // CONTROL: every symbol of Table 29-1 in a legal place, upper and lower case
  output q;
  reg q;
  input clk, d;
  table
    r 0 : ? : 0;
    R 1 : B : 1;
    f ? : 0 : -;
    F ? : 1 : -;
    p 0 : ? : 0;
    P 1 : ? : 1;
    n ? : ? : -;
    N ? : ? : -;
    * ? : ? : -;
    ? * : ? : -;
    (0?) 0 : b : 0;
    (x1) 1 : X : 1;
    ? ? : x : x;
  endtable
endprimitive
primitive sym_mux (o, c, a, b);   // CONTROL: the abbreviated multiplexer of 29.4
  output o;
  input c, a, b;
  table
    0 1 ? : 1;
    0 0 ? : 0;
    1 ? 1 : 1;
    1 ? 0 : 0;
    x 0 0 : 0;
    x 1 1 : 1;
  endtable
endprimitive
''')
add('r27_too_few_inputs', CTRL + '''primitive few_in (o, a, b);
  output o;
  input a, b;
  table
    0 : 1;   // ILLEGAL: one input field of two
  endtable
endprimitive
''')
add('r27_too_many_inputs', CTRL + '''primitive many_in (o, a, b);
  output o;
  input a, b;
  table
    0 0 1 : 1;   // ILLEGAL: three input fields of two
  endtable
endprimitive
''')
add('r27_sequential_no_state', CTRL + '''primitive seq_nostate (q, clk, d);
  output q;
  reg q;
  input clk, d;
  table
    (01) 0 : 0;   // ILLEGAL: a sequential row without a current state field
  endtable
endprimitive
''')
add('r28_conflicts', '''primitive conf_seq (q, clk, d);
  output q;
  reg q;
  input clk, d;
  table
    (01) 0 : ? : 0;
    (01) 0 : ? : 1;   // ILLEGAL: the same inputs and state give another output
  endtable
endprimitive
primitive conf_q (o, a, b);
  output o;
  input a, b;
  table
    0 ? : 0;
    0 1 : 1;   // ILLEGAL: 0 1 is also covered by 0 ? with output 0
  endtable
endprimitive
primitive conf_ok (o, a, b);   // CONTROL: the same row twice with the same output
  output o;
  input a, b;
  table
    0 1 : 1;
    0 1 : 1;
  endtable
endprimitive
''')
add('r29_all_x', '''primitive allx_seq (q, a, b);
  output q;
  reg q;
  input a, b;
  table
    x x : ? : 1;   // ILLEGAL: all inputs x and the output is not x
  endtable
endprimitive
primitive allx_q (o, a, b);
  output o;
  input a, b;
  table
    ? ? : 1;   // ILLEGAL (interpretation): ? covers all inputs x, and the output is 1
  endtable
endprimitive
primitive allx_ok (o, a, b);   // CONTROL: all inputs x give x
  output o;
  input a, b;
  table
    x x : x;
    0 0 : 0;
  endtable
endprimitive
''')
add('r30_edge_all_inputs', '''primitive edge_unspec (q, clk, d);   // legal: transitions that are not listed default to x
  output q;
  reg q;
  input clk, d;
  table
    (01) 0 : ? : 0;
    (01) 1 : ? : 1;
  endtable
endprimitive
primitive edge_srff (q, s, r);   // CONTROL: example 1 of 29.7
  output q;
  reg q;
  input s, r;
  initial q = 1'b1;
  table
    1 0 : ? : 1;
    f 0 : 1 : -;
    0 r : ? : 0;
    0 f : 0 : -;
    1 1 : ? : 0;
  endtable
endprimitive
primitive d_edge_ff (q, clock, data);   // CONTROL: the rising edge flip-flop of 29.6
  output q;
  reg q;
  input clock, data;
  table
    (01) 0 : ? : 0;
    (01) 1 : ? : 1;
    (0?) 1 : 1 : 1;
    (0?) 0 : 0 : 0;
    (?0) ? : ? : -;
    ? (??) : ? : -;
  endtable
endprimitive
primitive latch (q, ena_, data);   // CONTROL: the latch of 29.5
  output q;
  reg q;
  input ena_, data;
  table
    0 1 : ? : 1;
    0 0 : ? : 0;
    1 ? : ? : -;
  endtable
endprimitive
primitive jk_edge_ff (q, clock, j, k, preset, clear);   // CONTROL: level and edge entries mixed (29.9)
  output q;
  reg q;
  input clock, j, k, preset, clear;
  table
    ? ?? 01 : ? : 1;
    ? ?? *1 : 1 : 1;
    ? ?? 10 : ? : 0;
    ? ?? 1* : 0 : 0;
    r 00 00 : 0 : 1;
    r 00 11 : ? : -;
    r 01 11 : ? : 0;
    r 10 11 : ? : 1;
    r 11 11 : 0 : 1;
    r 11 11 : 1 : 0;
    f ?? ?? : ? : -;
    b *? ?? : ? : -;
    b ?* ?? : ? : -;
  endtable
endprimitive
''')
add('r31_instances', '''primitive ctl2 (o, a, b);
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
module top;
  logic a, b;
  wire y1, y2, y3, y4, y5, y6, y7;
  wire [3:0] ya, yb;
  ctl2 i1 (y1, a, b);                    // CONTROL: named instance
  ctl2 (y2, a, b);                       // CONTROL: unnamed instance
  ctl2 #5 i3 (y3, a, b);                 // CONTROL: one delay
  ctl2 #(1, 2) i4 (y4, a, b);            // CONTROL: two delays
  ctl2 (strong0, weak1) i5 (y5, a, b);   // CONTROL: drive strength
  ctl2 i6 [3:0] (ya, a, b);              // CONTROL: array of instances
  ctl2 i7 (y6, a, b), i8 (y7, b, a);     // CONTROL: two instances in one statement
  and g6 [3:0] (yb, a, b);               // CONTROL: the same array of gates
endmodule
''')
add('r32_three_delays', '''primitive ctl3 (o, a, b);
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
module top;
  logic a, b;
  wire y1;
  ctl3 #(1, 2, 3) i1 (y1, a, b);   // ILLEGAL: only two delays may be specified
endmodule
''')
add('r33_terminal_count', '''primitive ctl4 (o, a, b);
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
module top;
  logic a, b;
  wire y1, y2, y3;
  ctl4 i1 (y1, a, b);      // CONTROL: three terminals
  ctl4 i2 (y2, a);         // ILLEGAL (interpretation): too few terminals
  ctl4 i3 (y3, a, b, a);   // ILLEGAL (interpretation): too many terminals
endmodule
''')
only = sys.argv[1:]
for rid, src in R.items():
    if only and rid not in only: continue
    d = f'{EV}/chapter-29/repro/{rid}'
    if not os.path.isdir(d):
        subprocess.run(COV + ['repro', '-c', '29', 'new', rid], check=True, stdout=subprocess.DEVNULL)
    with open(f'{d}/{rid}.sv', 'w', newline='\n') as fh: fh.write(src)
print(len(R), 'repros written')
