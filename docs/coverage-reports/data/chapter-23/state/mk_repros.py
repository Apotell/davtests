import os, subprocess, sys
EV = 'D:/Apotelle/davtests/out/coverage-report'
COV = ['python', 'C:/Users/pmjan/.claude/skills/lrm-coverage-report/scripts/cov.py', '-e', EV]
R = {}
R['r01_header_import_no_ports'] = r'''package p;
  int x;
endpackage
module ok1 import p::*; (input a);
endmodule
module ok2 import p::*; #(parameter int W = 1) ();
endmodule
module bad import p::*;
endmodule
'''
R['r02_implicit_port_named_connection'] = r'''module m(a[3:0], b);
  input [7:0] a;
  input b;
endmodule
module top;
  wire [3:0] x;
  wire y;
  m u1(x, y);
  m u2(.b(y), .a(x));
endmodule
'''
R['r03_non_ansi_range_mismatch'] = r'''module ok(a);
  input [7:0] a;
  wire [7:0] a;
endmodule
module m1(a);
  input [7:0] a;
  wire [3:0] a;
endmodule
module m2(a);
  input [7:0] a;
  logic [0:7] a;
endmodule
module m3(a);
  output [7:0] a;
  reg a;
endmodule
'''
R['r04_ansi_duplicate_port_name'] = r'''module ok(input .p(a), input .q(b));
  logic a, b;
endmodule
module bad(input .p(a), input .p(b));
  logic a, b;
endmodule
'''
R['r05_port_event'] = r'''module ok(input logic e0);
endmodule
module m(input event e);
endmodule
'''
R['r06_default_unpacked'] = r'''module ok(input logic [1:0] a = 2'b00);
endmodule
module bad(input logic a [1:0] = '{1'b0, 1'b0});
endmodule
'''
R['r07_default_name_connection'] = r'''module m(input logic a = 1'b1, input logic b = 1'b0);
endmodule
module top;
  logic b;
  m u1(.a(), .b);
  m u2(.*);
  m u3(.a, .b);
  m u4(.a(1'b0), .b);
endmodule
'''
R['r08_name_connection_type'] = r'''module m(input logic [7:0] a);
endmodule
module top;
  logic [7:0] a8;
  logic [3:0] a;
  m u1(.a(a8));
  m u2(.a);
  m u3(.*);
endmodule
'''
R['r09_extern_module'] = r'''extern module a(input x, output y);
module a(input x, output y);
  assign y = x;
endmodule
extern module b(input x, output y);
module b(input x);
endmodule
extern module c #(parameter int W = 1) (input [W-1:0] x);
module c(.*);
endmodule
module top;
  wire w1, w2, w3;
  a u1(w1, w2);
  c u2(w3);
endmodule
'''
R['r10_no_parentheses'] = r'''module empty_m;
endmodule
module top;
  empty_m u1();
  empty_m u2;
endmodule
'''
R['r11_wildcard_twice'] = r'''module m(input a, b);
endmodule
module top;
  wire a, b;
  m u1(.*);
  m u2(.*, .a(b));
  m u3(.*, .*);
endmodule
'''
R['r12_named_connection_errors'] = r'''module m(input a, output o, inout e);
endmodule
module top;
  wire a, b, c, d, e;
  m u1(.a(a), .o(c), .e(e));
  m u2(.a(a), .zz(b), .o(c), .e(e));
  m u3(.a(a), .a(b), .o(c), .e(e));
  m u4(.o(c), .o(d), .a(a), .e(e));
endmodule
'''
R['r13_ordered_connections'] = r'''module m(input a, input b);
endmodule
module top;
  wire x, y, z;
  m u1(x, y);
  m u2(x, y, z);
  m u3(, y);
endmodule
'''
R['r14_variable_port_rules'] = r'''module sub_o(output logic o);
endmodule
module sub_io(inout wire w);
endmodule
module sub_ref(ref logic r);
endmodule
module top;
  logic v1, v2, v3, v4;
  int iv;
  wire n;
  sub_o u1(.o(v1));
  initial v1 = 1'b1;
  sub_o u2(.o(v2));
  assign v2 = 1'b1;
  sub_io u3(.w(v3));
  sub_ref u4();
  sub_ref u5(.r(iv));
  sub_ref u6(.r(v4));
  sub_o u7(.o(n));
  sub_o u8(.o(n));
endmodule
'''
R['r15_array_ports'] = r'''module sub(input logic [3:0] d [1:0], input logic s);
endmodule
module leafc(input logic i);
endmodule
module top;
  logic [3:0] a [1:0];
  logic [3:0] b [2:0];
  logic [3:0] c [1:0][1:0];
  logic s;
  logic [1:0] p2;
  logic [2:0] p3;
  sub u1(a, s);
  sub u2(b, s);
  sub u3(c, s);
  leafc ar1 [1:0] (p2);
  leafc ar2 [1:0] (p3);
endmodule
'''
R['r16_net_type_merge'] = r'''module s_wand(inout wand w);
endmodule
module s_wire(inout wire w);
endmodule
module s_uwire(inout uwire w);
endmodule
module top;
  wor n1;
  wire n2;
  wire n3;
  s_wand u1(n1);
  s_wand u2(n2);
  s_uwire u3(n3);
  s_wire u4(n3);
endmodule
'''
R['r17_port_coercion'] = r'''module s1(input wire a);
  assign a = 1'b1;
endmodule
module s2(output wire o);
  wire w = o;
endmodule
module top;
  wire x, y;
  s1 u1(x);
  s2 u2(y);
endmodule
'''
R['r18_nested_modules'] = r'''module outer(input d, output q);
  wire w;
  module inner(input i, output o);
    assign o = i & w;
  endmodule
  inner u(d, q);
endmodule
module outer2;
  module np;
    wire z;
  endmodule
endmodule
module top;
  wire a, b;
  outer o1(a, b);
endmodule
'''
R['r19_hier_names_binding'] = r'''module leaf;
  int x;
  task tk;
  endtask
  function int fn();
    return 1;
  endfunction
endmodule
module mid;
  leaf l();
  int y;
endmodule
module top;
  mid m();
  leaf arr [1:0] ();
  int r;
  initial begin
    r = m.l.x;
    r = top.m.l.x;
    r = $root.top.m.l.x;
    r = arr[1].x;
    m.l.tk;
    r = m.l.fn();
    r = m.y;
    r = m.l.nosuch;
  end
endmodule
'''
R['r20_named_block_names'] = r'''module top;
  int r;
  initial begin : blk
    static int sv = 1;
    r = sv;
    begin : inner
      static int iv = 2;
      r = iv;
      r = sv;
    end
  end
  initial r = blk.sv;
  initial r = top.blk.sv;
  initial r = blk.inner.iv;
endmodule
'''
R['r21_automatic_hier_ref'] = r'''module top;
  int r;
  function automatic int fa();
    int a = 1;
    return a;
  endfunction
  function int fs();
    static int b = 1;
    return b;
  endfunction
  initial begin
    r = fs.b;
    r = fa.a;
  end
endmodule
'''
R['r22_checker_hier_ref'] = r'''checker chk(logic c);
  int v;
endchecker
module top;
  logic clk;
  int r;
  chk c1(clk);
  initial r = c1.v;
endmodule
'''
R['r23_scope_duplicates'] = r'''module m;
  int v;
  int v;
  task t;
  endtask
  int t;
  wire n;
  logic a;
  not n(n, a);
endmodule
'''
R['r24_upward_task_function'] = r'''module low;
  int r;
  initial begin
    tk;
    r = top.v;
    r = fn();
  end
endmodule
module top;
  int v;
  task tk;
  endtask
  function int fn();
    return 1;
  endfunction
  low l();
endmodule
'''
R['r25_param_overrides'] = r'''module m #(parameter int W = 1, parameter int D = 2, localparam int L = 3) ();
endmodule
module top;
  m #(4, 8) u1();
  m #(4, 8, 9) u2();
  m #(.W(1), .W(2)) u3();
  m #(.Z(1)) u4();
  m #(.L(1)) u5();
  m #(.W(1), .D(2)) u6();
endmodule
'''
R['r26_defparam_rules'] = r'''module leaf #(parameter int P = 1, localparam int L = 2) ();
endmodule
module top;
  int v = 3;
  leaf u1();
  leaf u2();
  leaf u3();
  defparam u1.P = 5;
  defparam u2.P = v;
  defparam u1.Q = 1;
  defparam nosuch.P = 1;
  defparam u3.L = 9;
  defparam u3.P = u2.P;
endmodule
'''
R['r27_defparam_generate'] = r'''module flop #(parameter int xyz = 0) ();
endmodule
module top;
  genvar i;
  for (i = 0; i < 4; i = i + 1) begin : somename
    flop my_flop();
    defparam somename[i+1].my_flop.xyz = i;
  end
endmodule
'''
R['r28_bind_rules'] = r'''interface ifc;
endinterface
module chk;
endmodule
module tgt_m;
endmodule
interface tgt_i;
endinterface
module top;
  tgt_m t1();
  tgt_i i1();
endmodule
bind tgt_m chk c2();
bind tgt_i ifc c3();
bind tgt_i chk c1();
'''
R['r29_specparam_binding'] = r'''module m(input a, output b);
  specparam tRise = 5;
  specify
    specparam tFall = 6;
    (a => b) = (tRise, tFall);
  endspecify
  assign b = a;
endmodule
'''
R['r30_upward_variable'] = r'''module low;
  int r;
  initial begin
    r = v;
    r = nosuch;
  end
  function int f2();
    return v;
  endfunction
endmodule
module top;
  int v;
  low l();
endmodule
'''
R['r31_param_mixed'] = r'''module m #(parameter int W = 1, parameter int D = 2) ();
endmodule
module top;
  m #(4, .D(8)) u1();
endmodule
'''
R['r32_no_top_level'] = r'''package p;
  int x;
endpackage
'''
R['r33_interconnect_unresolved'] = r'''module leaf(inout interconnect p);
endmodule
module top;
  interconnect n1;
  wire n2;
  leaf u1(n1);
  leaf u2(n2);
endmodule
'''
only = sys.argv[1:]
for rid, src in R.items():
    if only and rid not in only:
        continue
    d = f'{EV}/chapter-23/repro/{rid}'
    if not os.path.isdir(d):
        subprocess.run(COV + ['repro', '-c', '23', 'new', rid], check=True, stdout=subprocess.DEVNULL)
    with open(f'{d}/{rid}.sv', 'w', newline='\n') as fh:
        fh.write(src)
print(len(R), 'repros written')
