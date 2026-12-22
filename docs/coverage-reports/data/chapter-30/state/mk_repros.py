import os, subprocess, sys
EV = 'D:/Apotelle/davtests/out/coverage-report'
COV = ['python', 'C:/Users/pmjan/.claude/skills/lrm-coverage-report/scripts/cov.py', '-e', EV]
R = {}
R['r01_simple_paths'] = r'''module top (input a, b, c, d, input [3:0] v, w, output q, q1, q2, output [3:0] z, output [1:0] y);
  specparam tr = 3, tf = 4;
  specify
    (a => q) = 10;                       // 4 parallel, one value
    (b => q) = (12);                     // 5 parentheses
    (c, d *> q) = 18;                    // 6 full, two sources
    (a, b, c *> q1, q2) = 10;            // 7 multiple paths (30.4.6)
    (v => z) = (tr, tf);                 // 8 two vectors, same size
    (a *> z) = 1;                        // 9 scalar to vector, full
    (v *> y) = 2;                        // 10 vectors of different sizes, full
    (a => q1) = (1, 2, 3);               // 11 three values
    (b => q1) = (1, 2, 3, 4, 5, 6);      // 12 six values
    (c => q1) = (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12); // 13 twelve values
    (d => q1) = 1:2:3;                   // 14 min:typ:max
    (a => q2) = (1:2:3, 4:5:6);          // 15 two min:typ:max
    (b => q2) = -1;                      // 16 negative value
    (v[0] => z[1]) = 5;                  // 17 bit-selects
    (w[3:2] *> z[1:0]) = 5;              // 18 part-selects
  endspecify
endmodule
'''
R['r02_polarity'] = r'''module top (input a, b, c, output q, q1, q2);
  specify
    (a => q) = 1;                        // 3 unknown polarity, parallel
    (b *> q) = 1;                        // 4 unknown polarity, full
    (c +*> q1) = 1;                      // 5 positive, full
    (c, b -*> q2) = 1;                   // 6 negative, full, two sources
  endspecify
endmodule
'''
R['r03_edge_sensitive'] = r'''module top (input clk, input [3:0] clkv, input d, output q, output [3:0] qv, output q2);
  specify
    (posedge clk => (q +: d)) = (10, 8);          // 3 positive polarity, data source
    (negedge clkv[0] => (q -: d)) = (10, 8);      // 4 negative polarity
    (clk => (q : d)) = (10, 8);                   // 5 no edge identifier
    (edge clk => (q : d)) = 3;                    // 6 edge identifier
    (posedge clk => q) = 4;                       // 7 no data source
    (posedge clk *> q, q2) = 4;                   // 8 full, list of destinations
    (negedge clkv *> (qv : d)) = 5;               // 9 full, data source, vector
    (posedge clk => (qv[2] : d)) = (6, 7);        // 10 bit-select destination
  endspecify
endmodule
'''
R['r04_state_dependent'] = r'''module top (input a, b, opcode, input [1:0] op2, input clk, input d, input reset, output out, output [3:0] o1, output q);
  specparam noninvrise = 1, noninvfall = 2;
  specify
    if (a) (b => out) = (3, 4);                    // 4 simple, one operand
    if (~b) (a => out) = (noninvrise, noninvfall); // 5 bitwise negation
    if (op2 == 2'b01) (a => o1[0]) = (5.6, 8.0);   // 6 equality
    if (a && !b || reset) (b *> o1) = 2;           // 7 logical operators
    if ({a, b} == 2'b10) (d *> o1) = 2;            // 8 concatenation
    if (&op2) (clk *> o1) = 2;                     // 9 reduction
    if (a ? b : d) (reset => out) = 2;             // 10 conditional operator
    if (!reset && !a) (posedge clk => (q +: d)) = (10, 8); // 11 edge-sensitive, state-dependent
    ifnone (a => out) = 7;                         // 12 ifnone
  endspecify
endmodule
'''
R['r05_ifnone_valid'] = r'''module top (input a, b, i1, i2, input [1:0] opcode, input CLK, D, output out, output [3:0] o1, output Q);
  specify
    if (a) (b => out) = (1, 1);                    // 3
    ifnone (b => out) = (2, 2);                    // 4 valid: same source and destination
    if (opcode == 2'b01) (i1 => o1[0]) = (5.6, 8.0); // 5
    ifnone (i1 => o1[0]) = (15.0, 15.0);           // 6 valid
    if (a) (posedge CLK => (Q +: D)) = (1, 1);     // 7 edge-sensitive path with the ifnone below
    ifnone (CLK => Q) = (2, 2);                    // 8 valid (LRM Example 1)
  endspecify
endmodule
'''
R['r06_ifnone_with_unconditional'] = r'''module top (input a, b, output out, output out2);
  specify
    if (a) (b => out2) = (2, 2);                   // 3 control: ifnone alone for out2
    ifnone (b => out2) = (1, 1);                   // 4 control
    if (a) (b => out) = (2, 2);                    // 5
    if (b) (a => out) = (2, 2);                    // 6
    ifnone (a => out) = (1, 1);                    // 7 ifnone for (a => out)
    (a => out) = (1, 1);                           // 8 illegal: unconditional path for the same module path
  endspecify
endmodule
'''
R['r07_ifnone_edge_sensitive'] = r'''module top (input a, clk, d, output out, q);
  specify
    ifnone (a => out) = (1, 1);                    // 3 control: simple
    ifnone (posedge clk => (q +: d)) = (1, 1);     // 4 illegal: ifnone takes only a simple path
  endspecify
endmodule
'''
R['r08_edge_state_mismatched_selects'] = r'''module top (input clk, reset, data, output [3:0] q);
  specify
    if (reset) (posedge clk => (q[3:0] : data)) = (10, 5);  // 3 part-select destination
    if (!reset) (posedge clk => (q[0] : data)) = (15, 8);   // 4 bit-select destination: illegal pair (LRM Example 4)
  endspecify
endmodule
'''
R['r09_edge_state_unique'] = r'''module top (input clk, reset, cntrl, data, output [3:0] q);
  specify
    (posedge clk => (q[0] : data)) = (10, 5);       // 3 unique edge
    (negedge clk => (q[0] : data)) = (20, 12);      // 4 unique edge
    if (reset) (posedge clk => (q[1] : data)) = (15, 8);           // 5 unique condition
    if (!reset && cntrl) (posedge clk => (q[1] : data)) = (6, 2);  // 6 unique condition
  endspecify
endmodule
'''
R['r10_edge_duplicate'] = r'''module top (input clk, reset, data, output [3:0] q);
  specify
    if (reset) (posedge clk => (q[0] : data)) = (10, 5);   // 3
    if (reset) (posedge clk => (q[0] : data)) = (15, 8);   // 4 same edge and condition as line 3 (interpretation)
  endspecify
endmodule
'''
R['r11_parallel_width_mismatch'] = r'''module top (input [3:0] v, input [1:0] n, input s, output [3:0] z, output [7:0] w, output t);
  specify
    (v => z) = 1;                                  // 3 control: same width
    (v => w) = 1;                                  // 4 illegal: 4 bits to 8 bits
    (n => z) = 1;                                  // 5 illegal: 2 bits to 4 bits
    (s => z) = 1;                                  // 6 illegal: 1 bit to 4 bits
    (v => t) = 1;                                  // 7 illegal: 4 bits to 1 bit
    (s => t) = 1;                                  // 8 control: scalar to scalar
  endspecify
endmodule
'''
R['r12_parallel_select_width'] = r'''module top (input [7:0] v, output [7:0] z);
  specify
    (v[3:0] => z[3:0]) = 1;                        // 3 control: same width
    (v[3:0] => z[1:0]) = 1;                        // 4 illegal: 4 bits to 2 bits
  endspecify
endmodule
'''
R['r13_source_not_input'] = r'''module top (input a, output q, output q2);
  wire w;
  specify
    (a => q) = 1;                                  // 4 control: input to output
    (q => q2) = 1;                                 // 5 illegal: the source is an output port
    (w => q2) = 1;                                 // 6 illegal: the source is not a port
  endspecify
endmodule
'''
R['r14_destination_not_output'] = r'''module top (input a, b, output q);
  wire w;
  specify
    (a => q) = 1;                                  // 4 control: output
    (a => b) = 1;                                  // 5 illegal: the destination is an input port
    (a => w) = 1;                                  // 6 illegal: the destination is not a port
  endspecify
endmodule
'''
R['r15_destination_variable'] = r'''module top (input a, output reg q, inout io, output wire n);
  specify
    (a => q) = 1;                                  // 3 variable destination
    (a => io) = 2;                                 // 4 inout destination
    (io => n) = 3;                                 // 5 inout source
  endspecify
endmodule
'''
R['r16_specify_in_program'] = r'''module ctl (input a, output q);
  specify
    (a => q) = 1;                                  // 3 control: in a module
  endspecify
endmodule
program p (input a, output q);
  specify
    (a => q) = 1;                                  // 8 illegal: specify block in a program
  endspecify
endprogram
'''
R['r17_specify_in_interface'] = r'''module ctl (input a, output q);
  specify
    (a => q) = 1;                                  // 3 control: in a module
  endspecify
endmodule
interface ifc (input a, output q);
  specify
    (a => q) = 1;                                  // 8 illegal: specify block in an interface
  endspecify
endinterface
'''
R['r18_specify_outside_module'] = r'''module ctl (input a, output q);
  specify
    (a => q) = 1;                                  // 3 control: in a module
  endspecify
endmodule
specify
  specparam s = 1;                                 // 8 illegal: specify block outside a module
endspecify
'''
R['r19_path_outside_specify'] = r'''module top (input a, output q, output q2);
  specify
    (a => q) = 1;                                  // 3 control: inside a specify block
  endspecify
  (a => q2) = 1;                                 // 5 illegal: a module path outside a specify block
endmodule
'''
R['r20_two_specify_blocks'] = r'''module top (input a, output q, q2, q3);
  specify
  endspecify                                       // 3 empty block
  specify
    specparam t = 2;
    (a => q) = t;
  endspecify
  specify
    (a => q2) = 1;
  endspecify
  initial begin
    specify                                        // 13 illegal: inside a procedural block
      (a => q3) = 1;
    endspecify
  end
endmodule
'''
R['r21_specify_in_generate'] = r'''module top #(parameter P = 1) (input a, output q);
  if (P) begin : g
    specify
      (a => q) = 1;                                // 4 illegal: specify block in a generate block
    endspecify
  end
endmodule
'''
R['r22_delay_count_4'] = r'''module top (input a, output q, output q2);
  specify
    (a => q) = (1, 2, 3);                          // 3 control: three values
    (a => q2) = (1, 2, 3, 4);                      // 4 illegal: four values
  endspecify
endmodule
'''
R['r23_delay_count_5'] = r'''module top (input a, output q, output q2);
  specify
    (a => q) = (1, 2, 3);                          // 3 control: three values
    (a => q2) = (1, 2, 3, 4, 5);                   // 4 illegal: five values
  endspecify
endmodule
'''
R['r24_delay_count_13'] = r'''module top (input a, output q, output q2);
  specify
    (a => q) = (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12);        // 3 control: twelve values
    (a => q2) = (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13);   // 4 illegal: thirteen values
  endspecify
endmodule
'''
R['r25_delay_not_constant'] = r'''module top (input a, input [3:0] n, output q, q2, q3);
  specparam sp = 3;
  parameter P = 2;
  int v = 5;
  specify
    (a => q) = sp;                                 // 6 control: specparam
    (a => q2) = 1.5;                               // 7 control: real literal
    (a => q3) = v;                                 // 8 illegal: a variable is not a constant expression
  endspecify
endmodule
'''
R['r26_delay_input_port'] = r'''module top (input a, input [3:0] n, output q, q2);
  specify
    (a => q) = 4;                                  // 3 control: literal
    (a => q2) = n;                                 // 4 illegal: an input port is not a constant expression
  endspecify
endmodule
'''
R['r27_pathpulse'] = r'''module top (input clk, clr, output q);
  specify
    (clk => q) = 12;                               // 3
    specparam PATHPULSE$clk$q = (2);               // 4 control: reject limit only
    specparam PATHPULSE$clr$q = (2, 9);            // 5 illegal-looking but legal: reject and error limit (LRM Syntax 30-7)
  endspecify
endmodule
'''
R['r28_pathpulse_limits_order'] = r'''module top (input clk, output q);
  specify
    (clk => q) = 12;                               // 3
    specparam PATHPULSE$ = (3);                    // 4 control: one limit for all paths
    specparam PATHPULSE$clk$q = (3, 7);            // 5 reject limit 3 and error limit 7, path-specific
  endspecify
endmodule
'''
R['r29_pulsestyle'] = r'''module top (input a, output out, out2, out3);
  specify
    pulsestyle_onevent out;                        // 3
    pulsestyle_ondetect out2, out3;                // 4
    showcancelled out;                             // 5
    noshowcancelled out2, out3;                    // 6
    (a => out) = 1;
    (a => out2) = 1;
    (a => out3) = 1;
  endspecify
endmodule
'''
R['r30_pulsestyle_after_path'] = r'''module top (input a, output out, out2);
  specify
    pulsestyle_ondetect out2;                      // 3 control: before the path declaration
    (a => out2) = 1;
    (a => out) = 1;
    pulsestyle_onevent out;                        // 6 illegal: out is already in a path declaration
  endspecify
endmodule
'''
R['r31_showcancelled_after_path'] = r'''module top (input a, b, output out, out2);
  specify
    showcancelled out2;                            // 3 control: before the path declaration
    (a => out2) = 1;
    (a => out) = 1;
    (b => out) = 2;
    showcancelled out;                             // 7 illegal: out is already in a path declaration (LRM example)
  endspecify
endmodule
'''
R['r32_condition_relational'] = r'''module top (input a, b, output out, out2);
  specify
    if (a == b) (a => out) = 1;                    // 3 control: equality is in Table 30-1
    if (a < b) (a => out2) = 1;                    // 4 illegal (interpretation): relational operators are not in Table 30-1
  endspecify
endmodule
'''
R['r33_condition_output_operand'] = r'''module top (input a, output out, out2);
  specify
    if (a) (a => out) = 1;                         // 3 control: an input port
    if (out) (a => out2) = 1;                      // 4 illegal (interpretation): an output port is not an allowed operand
  endspecify
endmodule
'''
R['r34_condition_function_call'] = r'''module top (input a, output out, out2);
  function bit f(bit x); return x; endfunction
  specify
    if (a) (a => out) = 1;                         // 4 control
    if (f(a)) (a => out2) = 1;                     // 5 illegal (interpretation): a function call is not an allowed operand
  endspecify
endmodule
'''
R['r35_parallel_edge_part_select'] = r'''module top (input clk, data, output [7:0] q);
  specify
    (posedge clk => (q[0] : data)) = 1;            // 3 control: bit-select destination
    (posedge clk => (q[3:0] : data)) = 1;          // 4 illegal: a parallel edge-sensitive destination is a scalar or a bit-select
  endspecify
endmodule
'''
R['r36_interface_terminals'] = r'''interface bus_if;
  logic req;
  logic ack;
endinterface
module top (bus_if bi, input a, output q);
  specify
    (bi.req => q) = 1;                             // 4 interface port as source
    (a => bi.ack) = 2;                             // 5 interface port as destination
  endspecify
endmodule
'''
R['r37_specparam_in_specify'] = r'''module top (input a, output q);
  specify
    specparam tRise = 150, tFall = 200;
    specparam tSetup = 70;
    (a => q) = (tRise, tFall);
    $setup(a, posedge a, tSetup);
  endspecify
endmodule
'''
R['r38_polarity_pos_parallel'] = r'''module top (input a, output q, q1, q2);
  specify
    (a => q) = 1;                        // 3 control: unknown polarity
    (a + => q1) = 1;                     // 4 control: positive polarity, with a blank between + and =>
    (a +=> q2) = 1;                      // 5 positive polarity as in LRM 30.4.7.2
  endspecify
endmodule
'''
R['r39_polarity_neg_parallel'] = r'''module top (input a, output q, q1, q2);
  specify
    (a => q) = 1;                        // 3 control: unknown polarity
    (a - => q1) = 1;                     // 4 control: negative polarity, with a blank between - and =>
    (a -=> q2) = 1;                      // 5 negative polarity as in LRM 30.4.7.3
  endspecify
endmodule
'''
R['r40_pathpulse_no_parens'] = r'''module top (input clk, clr, output q);
  specify
    (clk => q) = 12;                               // 3
    specparam PATHPULSE$ = 3;                      // 4 LRM 30.7.1 example form: no parentheses
    specparam PATHPULSE$clk$q = 5;                 // 5 same, path-specific
  endspecify
endmodule
'''
R['r41_condition_concat'] = r'''module top (input a, b, output out, out2);
  specify
    if (a) (a => out) = 1;                         // 3 control
    if ({a, b} == 2'b10) (b => out2) = 1;          // 4 concatenation operand (Table 30-1)
  endspecify
endmodule
'''
R['r42_condition_replication'] = r'''module top (input a, b, output out, out2);
  specify
    if (a) (a => out) = 1;                         // 3 control
    if ({2{a}} == 2'b11) (b => out2) = 1;          // 4 replication operand (Table 30-1)
  endspecify
endmodule
'''
R['r43_edge_no_data_source'] = r'''module top (input clk, d, output q, q1);
  specify
    (posedge clk => (q : d)) = 4;                  // 3 control: with a data source
    (posedge clk => q1) = 4;                       // 4 legal: the second form of parallel_edge_sensitive_path_description has no data source
  endspecify
endmodule
'''
R['r44_edge_no_data_source_full'] = r'''module top (input clk, d, output q, q1);
  specify
    (posedge clk *> (q : d)) = 4;                  // 3 control: with a data source
    (posedge clk *> q1) = 4;                       // 4 legal: the second form of full_edge_sensitive_path_description has no data source
  endspecify
endmodule
'''
R['r45_ifnone_mismatch'] = r'''module top (input a, b, c, output out, out2);
  specify
    if (a) (b => out) = (2, 2);                    // 3
    ifnone (b => out) = (1, 1);                    // 4 control: same source and destination
    if (a) (b => out2) = (2, 2);                   // 5
    ifnone (c => out2) = (1, 1);                   // 6 ifnone with another source than the state-dependent path (30.4.4.4)
  endspecify
endmodule
'''
only = sys.argv[1:]
for rid, src in R.items():
    if only and rid not in only:
        continue
    d = f'{EV}/chapter-30/repro/{rid}'
    if not os.path.isdir(d):
        subprocess.run(COV + ['repro', '-c', '30', 'new', rid], check=True, stdout=subprocess.DEVNULL)
    with open(f'{d}/{rid}.sv', 'w', newline='\n') as fh:
        fh.write(src)
print(len(R), 'repros written')
