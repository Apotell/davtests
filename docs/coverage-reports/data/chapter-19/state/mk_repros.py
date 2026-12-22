import os, subprocess, sys
EV = 'D:/Apotelle/davtests/out/coverage-report'
COV = ['python', 'C:/Users/pmjan/.claude/skills/lrm-coverage-report/scripts/cov.py', '-e', EV]
R = {}
R['r01_covergroup_scopes'] = r'''package p;
  covergroup cg_p(ref int v);
    coverpoint v;
  endgroup
endpackage
interface i_if(input logic clk);
  logic [3:0] a;
  covergroup cg_i @(posedge clk);
    coverpoint a;
  endgroup
  cg_i ci = new;
endinterface
program prg(input logic clk);
  logic [3:0] a;
  covergroup cg_g @(posedge clk);
    coverpoint a;
  endgroup
  cg_g cg = new;
endprogram
checker chk(logic clk, logic [3:0] a);
  covergroup cg_c @(posedge clk);
    coverpoint a;
  endgroup
  cg_c cc = new();
endchecker
class C;
  bit [3:0] a;
  covergroup cg_k;
    coverpoint a;
  endgroup
  function new();
    cg_k = new;
  endfunction
endclass
module top(input logic clk);
  int v;
  logic [3:0] a;
  covergroup cg_m @(posedge clk);
    coverpoint a;
  endgroup
  cg_m cm = new;
  p::cg_p cp = new(v);
  C k = new;
  i_if ii(clk);
  prg pg(clk);
  chk ck(clk, a);
endmodule
'''
R['r02_covergroup_extends'] = r'''class base;
  bit [3:0] a;
  covergroup g1;
    coverpoint a;
  endgroup
  function new();
    g1 = new;
  endfunction
endclass
class derived extends base;
  bit d;
  covergroup extends g1;          // legal: g1 is declared in base
    coverpoint d;
  endgroup
  function new();
    super.new();
  endfunction
endclass
class other;
  bit e;
  covergroup extends g2;          // error: no base class
    coverpoint e;
  endgroup
endclass
class derived2 extends base;
  bit f;
  covergroup extends g3;          // error: base declares no g3
    coverpoint f;
  endgroup
endclass
module top;
  logic [3:0] a;
  covergroup cg;
    coverpoint a;
  endgroup
  covergroup extends cg;          // error: extends outside a class
    coverpoint a;
  endgroup
endmodule
'''
R['r03_covergroup_formals'] = r'''module top;
  int v, w;
  logic clk;
  covergroup cg1(int lo, int hi = 10);
    coverpoint v { bins b = {[lo:hi]}; }
  endgroup
  covergroup cg2(inout int x);    // error: inout formal
    coverpoint x;
  endgroup
  covergroup cg3(ref int y);      // legal: ref acts as const ref
    coverpoint y;
  endgroup
  covergroup cg4(ref logic ck) @(posedge ck);   // legal: event uses a formal
    coverpoint v;
  endgroup
  cg1 c1 = new(1);                // legal: hi has a default
  cg1 c2 = new();                 // error: lo has no default
  cg3 c3 = new(w);                // legal
  cg4 c4 = new(clk);              // legal
  int r;
  initial r = c1.lo;              // error: formal read by hierarchical name
endmodule
'''
R['r04_coverage_events'] = r'''module top(input logic clk);
  int a;
  task t;
    a = a + 1;
  endtask
  function void f();
  endfunction
  covergroup cg1 @@(begin t);              // legal
    coverpoint a;
  endgroup
  covergroup cg2 @@(end f or begin t);     // legal
    coverpoint a;
  endgroup
  covergroup cg3 @(posedge clk);
    type_option.strobe = 1;                // legal
    coverpoint a;
  endgroup
  covergroup cg4 with function sample(int s);   // legal
    coverpoint s;
  endgroup
  covergroup cg5 @@(begin nosuch);         // control: no task nosuch
    coverpoint a;
  endgroup
  cg1 c1 = new;
  cg2 c2 = new;
  cg3 c3 = new;
  cg4 c4 = new;
  cg5 c5 = new;
  initial c4.sample(a);
endmodule
'''
R['r05_class_covergroups'] = r'''class C;
  bit [3:0] a;
  covergroup cg;
    coverpoint a;
  endgroup
  covergroup cg2;
    coverpoint a;
  endgroup
  function new();
    cg = new;                     // legal
    cg2 = new;                    // legal: second covergroup
  endfunction
  function void reset();
    cg = new;                     // error: assigned outside new()
  endfunction
endclass
class B;
  local bit [3:0] secret;
  protected bit [3:0] prot;
  covergroup g;
    coverpoint secret;            // legal: covers a local property
    coverpoint prot;
  endgroup
  function new();
    g = new;
  endfunction
endclass
class D extends B;
  covergroup extends g;
    coverpoint secret;            // error: new model for a local base property
  endgroup
  function new();
    super.new();
  endfunction
endclass
class E;
  int m_x;
  event m_z;
  covergroup cov1(int w) @m_z;
    option.weight = w;            // legal: option from an argument
    coverpoint m_x;
  endgroup
  function new(int p1);
    cov1 = new(p1);
  endfunction
endclass
module top;
  C c = new;
  E e = new(2);
  initial c.cg = null;            // error: assigned outside new()
endmodule
'''
R['r06_coverpoint_types'] = r'''module top(input logic clk);
  logic [7:0] a;
  real r;
  string s;
  covergroup cg @(posedge clk);
    cp1 : coverpoint a;                                 // legal
    bit [3:0] cp2 : coverpoint a;                       // legal: explicit type
    real cp3 : coverpoint r { bins b = {[0.0:1.0]}; }   // legal
    cp4 : coverpoint r { bins b = {[0.0:1.0]}; }        // legal: inferred real
    string cp5 : coverpoint s;                          // error: string type
    cp6 : coverpoint s;                                 // error: inferred string
    real cp7 : coverpoint r;                            // error: real, no bins
    cp8 : coverpoint r;                                 // error: real, no bins
    int cp9 : coverpoint s;                             // error: string to int
  endgroup
  cg c = new;
endmodule
'''
R['r07_coverpoint_labels'] = r'''module top;
  int i1, i2, i3;
  covergroup cg(ref int x, ref int y, input int c);
    coverpoint x;                 // legal: coverpoint x
    x : coverpoint y;             // error: label x already exists
    b : coverpoint y;             // legal
    cx : coverpoint x;            // legal
    option.weight = c;            // legal
    bit [7:0] d : coverpoint y[31:24];   // legal
    e : coverpoint x {
      option.weight = 2;          // legal
    }
    cross x, y {                  // legal: implicit coverpoint y
      option.weight = c;
    }
    b : cross y, x;               // error: label b already exists
  endgroup
  cg c1 = new(i1, i2, i3);
endmodule
'''
R['r08_syntax_rules'] = r'''module top(input logic clk);
  int v, w;
  covergroup cg1;
    e : coverpoint v;
    e.option.weight = 2;          // error: syntax error
  endgroup
  covergroup cg2;
    bit [3:0] coverpoint v;       // error: type without a label
  endgroup
  covergroup cg3 @(posedge clk);
    coverpoint v {
      bins s[] = default sequence;   // error: [] on default sequence
    }
  endgroup
  covergroup cg4;
    cpv : coverpoint v;
    cross cpv, v + w;             // error: expression in a cross
  endgroup
endmodule
'''
R['r09_covergroup_expressions'] = r'''module top(input logic clk);
  int v;
  int g;
  function automatic int f_ok(int x);
    return x + 1;
  endfunction
  function automatic int f_cref(const ref int x);
    return x;
  endfunction
  function automatic int f_ref(ref int x);
    return x;
  endfunction
  function automatic int f_out(int x, output int y);
    y = x;
    return x;
  endfunction
  covergroup cg(int lim, ref int rv) @(posedge clk);
    coverpoint v {
      bins b1 = {[0:f_ok(lim)]};      // legal
      bins b2 = {[0:f_cref(lim)]};    // legal: const ref
      bins b3 = {[0:f_ref(lim)]};     // error: ref argument
      bins b4 = {[0:f_out(lim, g)]};  // error: output argument
      bins b5 = {[0:g]};              // error: non-constant variable
      bins b6 = {[0:rv]};             // error: ref formal
    }
  endgroup
  cg c = new(3, v);
endmodule
'''
R['r10_class_constants'] = r'''class G;
  static const int glim = 3;
endclass
class K;
  const int lim;
  bit [3:0] a;
  covergroup cg;
    coverpoint a { bins b = {[0:lim]}; }   // legal
  endgroup
  function new();
    lim = 5;                      // legal: before cg = new
    cg = new;
  endfunction
endclass
class L;
  const int lim;
  bit [3:0] a;
  covergroup cg;
    coverpoint a { bins b = {[0:lim]}; }
  endgroup
  function new();
    cg = new;
    lim = 5;                      // error: after the constructor call
  endfunction
endclass
class M;
  const int lim;
  bit [3:0] a;
  covergroup cg;
    coverpoint a { bins b = {[0:lim]}; }
  endgroup
  function new();
    for (int i = 0; i < 1; i++) begin
      lim = 5;                    // error: in a loop with the call
      cg = new;
    end
  endfunction
endclass
class N;
  bit [3:0] a;
  covergroup cg;
    coverpoint a { bins b = {[0:G::glim]}; }   // error: constant of another class
  endgroup
  function new();
    cg = new;
  endfunction
endclass
'''
R['r11_value_bins'] = r'''module top(input logic clk);
  bit [9:0] v_a;
  real r;
  covergroup cg @(posedge clk);
    coverpoint v_a {
      bins a = { [0:63],65 };               // legal
      bins b[] = { [127:150],[148:191] };   // legal: duplicates kept
      bins c[] = { 200,201,202 };           // legal
      bins d = { [1000:$] };                // legal: $
      bins e[4] = { [300:399] };            // legal: fixed number
      bins others[] = default;              // legal
    }
    rp : coverpoint r {
      bins a1 = { [1.0:3.0] };                       // legal
      bins a2[] = { [1.0:3.0], 7.5 };                // legal
      bins a4 = { [$:0.0] };                         // legal
      bins a5[3] = { [10.0:20.0] };                  // legal
      bins d1 = default;                             // legal
    }
    rq : coverpoint r {
      bins q = { [0.0:1.0] };
      bins d2[] = default;                  // error: real default array
    }
  endgroup
  cg c = new;
endmodule
'''
R['r12_with_and_set_bins'] = r'''module top(input logic clk);
  bit [7:0] a, b;
  real r;
  int q[$];
  int fa[3];
  int aa[int];
  covergroup cg(int sq[$], int sf[3], int sa[int]) @(posedge clk);
    cpa : coverpoint a {
      bins mod3[] = {[0:255]} with (item % 3 == 0);   // legal
      bins even[] = cpa with (item % 2 == 0);         // legal: own name
      bins bad[] = cpb with (item > 1);               // error: other coverpoint
      bins s1[] = sq;                                 // legal: queue
      bins s2 = sf;                                   // legal: fixed array
      bins s3 = sa;                                   // error: associative array
    }
    cpb : coverpoint b;
    cpr : coverpoint r {
      bins rb = {[0.0:10.0]} with (item > 1.0);       // error: with on real bins
    }
  endgroup
  cg c = new(q, fa, aa);
endmodule
'''
R['r13_transition_bins'] = r'''module top(input logic clk);
  bit [3:0] v;
  real r;
  covergroup cg @(posedge clk);
    coverpoint v {
      bins t1 = (1 => 2 => 3);            // legal
      bins t2[] = (1,5 => 6,7);           // legal
      bins t3 = (3 [*3]);                 // legal
      bins t4 = (3 [-> 2] => 1);          // legal: single bin
      bins t5 = (1 => 3 [=2] => 4);       // legal: single bin
      bins sq = default sequence;         // legal
      bins e1[] = (3 [=2]);               // error: [] with unbounded length
      bins e2[] = (3 [-> 2]);             // error: [] with unbounded length
      bins e3 = (3 [*0]);                 // error: length 0
    }
    cpr : coverpoint r {
      bins rb = {[0.0:1.0]};
      bins rt = (1.0 => 2.0);             // error: real transition bin
    }
  endgroup
  cg c = new;
endmodule
'''
R['r14_wildcard_bins'] = r'''module top(input logic clk);
  bit [3:0] v;
  real r;
  covergroup cg @(posedge clk);
    coverpoint v {
      wildcard bins g12_15 = { 4'b11?? };     // legal
      wildcard bins t = (4'b000x => 4'b001x); // legal: wildcard transition
      bins xz = { 4'b10xz };                  // legal: 4-state value
    }
    cpr : coverpoint r {
      bins ok = {[0.0:1.0]};
      wildcard bins w = { [2.0:3.0] };        // error: wildcard on real
    }
  endgroup
  cg c = new;
endmodule
'''
R['r15_ignore_illegal_bins'] = r'''module top(input logic clk);
  bit [3:0] v;
  covergroup cg @(posedge clk);
    coverpoint v {
      ignore_bins i1 = {7, 8};            // legal
      ignore_bins i2 = (1 => 2 => 3);     // legal
      illegal_bins l1 = {9, 10};          // legal
      illegal_bins l2 = (4 => 5);         // legal
      ignore_bins i3 = (3 [=2]);          // error: unbounded length
      illegal_bins l3 = (3 [-> 2]);       // error: unbounded length
      ignore_bins i4 = default;           // error: default bin ignored
    }
  endgroup
  cg c = new;
endmodule
'''
R['r16_value_resolution'] = r'''module top(input logic clk);
  bit [2:0] p1;
  bit signed [2:0] p2;
  covergroup g1 @(posedge clk);
    coverpoint p1 {
      bins b1 = { 1, [2:5], [6:10]};      // warning: [6:10]
      bins b2 = {-1, [1:10], 15};         // warning: -1, [1:10], 15
    }
    coverpoint p2 {
      bins b3 = { 1, [2:5], [6:10]};      // warning: [2:5], [6:10]
      bins b4 = {-1, [1:10], 15};         // warning: [1:10], 15
      bins b5 = { 1, 2, 3 };              // control: no warning
    }
  endgroup
  g1 g = new;
endmodule
'''
R['r17_cross_rules'] = r'''module top(input logic clk);
  bit [3:0] a, b;
  real r;
  covergroup cg1 @(posedge clk);
    cpa : coverpoint a;
    cpb : coverpoint b;
    rp : coverpoint r { bins z = {[0.0:1.0]}; }
    x1 : cross cpa, cpb;            // legal
    x2 : cross a, b;                // legal: integral variables
    x3 : cross cpa, rp;             // legal: coverpoint of a real
    x4 : cross cpa, r;              // error: real variable
  endgroup
  covergroup cg2 @(posedge clk);
    cpc : coverpoint a;
    x5 : cross cpc, cpa;            // error: cpa belongs to cg1
  endgroup
  cg1 c1 = new;
  cg2 c2 = new;
  real cov;
  initial cov = c1.x1.get_coverage();   // legal
endmodule
'''
R['r18_cross_bins'] = r'''module top(input logic clk);
  int a;
  logic [7:0] b;
  covergroup cg @(posedge clk);
    cpa : coverpoint a {
      bins a1 = { [0:63] };
      bins a2 = { [64:127] };
      bins a3 = { [128:191] };
      bins a4 = { [192:255] };
    }
    cpb : coverpoint b {
      bins b1 = {0};
      bins b2 = { [1:84] };
      bins b3 = { [85:169] };
      bins b4 = { [170:255] };
    }
    c : cross cpa, cpb {
      bins c1 = ! binsof(cpa) intersect {[100:200]};     // legal
      bins c2 = binsof(cpa.a2) || binsof(cpb.b2);        // legal
      bins c3 = binsof(cpa.a1) && binsof(cpb.b4);        // legal
      ignore_bins ig = binsof(cpa.a3) && binsof(cpb.b1); // legal
      illegal_bins il = binsof(cpa.a4) && binsof(cpb.b3);   // legal
      bins bad = binsof(cpa.a9);                         // control: no bin a9
    }
  endgroup
  cg cv = new;
endmodule
'''
R['r19_cross_with'] = r'''module top(input logic clk);
  bit [3:0] a, b;
  covergroup cg @(posedge clk);
    cpa : coverpoint a;
    cpb : coverpoint b;
    x1 : cross cpa, cpb {
      bins eq = binsof(cpa) with (cpa == cpb);         // legal
      bins eq2 = x1 with (cpa == cpb) matches 2;       // legal
      bins any = x1 with (cpa > cpb) matches $;        // legal
      bins bad1 = x2 with (cpa == cpb);                // error: another cross
      bins bad2 = x1 with (cpa < cpb) matches 0;       // error: not positive
    }
    x2 : cross cpa, cpb;
  endgroup
  cg c = new;
endmodule
'''
R['r20_cross_set_types'] = r'''module mod_m;
  logic [31:0] a, b;
  covergroup cg(int cg_lim);
    coverpoint a;
    coverpoint b;
    aXb : cross a, b {
      function CrossQueueType myFunc1(int f_lim);
        for (int i = 0; i < f_lim; ++i)
          myFunc1.push_back('{i,i});
      endfunction
      bins one = myFunc1(cg_lim);                  // legal
      bins two = '{ '{1,2}, '{3,4} };              // legal
      bins three = myFunc1(cg_lim) matches 2;      // legal
    }
  endgroup
  cg cg_inst = new(3);
  CrossValType cv;                                 // error: type local to the cross
  initial void'(cg_inst.aXb.myFunc1(1));           // error: function local to the cross
endmodule
'''
R['r21_instance_options'] = r'''module top(input logic clk);
  bit [3:0] a_var, b_var, d_var;
  covergroup g1(int w, string instComment) @(posedge clk);
    option.per_instance = 1;               // legal
    option.comment = instComment;          // legal
    option.goal = 90;                      // legal
    option.goal = 95;                      // error: goal set twice
    a : coverpoint a_var {
      option.auto_bin_max = 128;           // legal
      option.per_instance = 1;             // error: covergroup only
      option.cross_num_print_missing = 2;  // error: not a coverpoint option
      option.name = "a";                   // error: covergroup only
    }
    b : coverpoint b_var {
      option.weight = w;                   // legal
      option.get_inst_coverage = 1;        // error: covergroup only
    }
    d : coverpoint d_var {
      option.weight = -1;                  // error: negative weight
    }
    c1 : cross a, b {
      option.cross_retain_auto_bins = 1;   // legal
      option.auto_bin_max = 4;             // error: not a cross option
      option.detect_overlap = 1;           // error: not a cross option
    }
  endgroup
  g1 gi = new(2, "x");
endmodule
'''
R['r22_type_options'] = r'''module top(input logic clk);
  bit [3:0] a_var, b_var;
  covergroup g1(int w) @(posedge clk);
    type_option.comment = "Coverage model";   // legal
    type_option.strobe = 1;                   // legal
    type_option.merge_instances = 1;          // legal
    type_option.real_interval = 0.5;          // legal
    a : coverpoint a_var {
      type_option.weight = 3;                 // legal
      type_option.strobe = 1;                 // error: covergroup only
    }
    b : coverpoint b_var {
      type_option.weight = w;                 // error: not constant
    }
    c : cross a, b {
      type_option.merge_instances = 1;        // error: covergroup only
      type_option.real_interval = 2.0;        // error: not a cross option
    }
  endgroup
  g1 gi = new(2);
endmodule
'''
R['r23_coverage_methods'] = r'''module top(input logic clk);
  int a, b, covered, total;
  real r;
  covergroup cg(int xb, ref int x) @(posedge clk);
    cx : coverpoint x { bins xbins[] = { [0:xb] }; }
    cxx : cross cx, b;
  endgroup
  cg cv1 = new(1, a);
  initial begin
    cv1.sample();                                   // legal
    r = cv1.get_coverage();                         // legal
    r = cv1.get_inst_coverage(covered, total);      // legal
    r = cv1.cx.get_inst_coverage(covered, total);   // legal
    r = cg::cx::get_coverage(covered, total);       // legal
    r = cg::get_coverage();                         // legal
    cv1.set_inst_name("cv1");                       // legal
    cv1.cx.start();                                 // legal
    cv1.cxx.stop();                                 // legal
    r = cg::get_inst_coverage();                    // error: needs the . operator
    cv1.cx.sample();                                // error: covergroup only
    cv1.cx.set_inst_name("x");                      // error: covergroup only
  end
endmodule
'''
R['r24_sample_override'] = r'''module top(input logic clk);
  bit a, c;
  int b;
  covergroup p_cg with function sample(bit a, int x);   // legal
    coverpoint x;
    cross x, a;
  endgroup : p_cg
  p_cg cg1 = new;
  covergroup g2 with function sample(bit s, int y);
    coverpoint y iff (s);             // legal: guard
    option.weight = y;                // error: sample formal in an option
  endgroup
  covergroup C1 (int v) with function sample (int v, bit b);   // error: v twice
    coverpoint v;
    option.per_instance = b;          // error: b only for a coverpoint
    option.weight = v;                // error: v is ambiguous
  endgroup
  covergroup g3 with function sample(output int o);   // error: output
    coverpoint o;
  endgroup
  property p1;
    int x;
    @(posedge clk) (a, x = b) ##1 (c, cg1.sample(a, x));   // legal
  endproperty
  c1 : cover property (p1);
  function automatic void F(int j);
    bit d;
    cg1.sample(d, j);                 // legal
  endfunction
endmodule
'''
R['r25_coverage_system_tasks'] = r'''module top;
  real r;
  initial begin
    $set_coverage_db_name("cov.db");   // legal
    $load_coverage_db("cov.db");       // legal
    r = $get_coverage();               // legal
  end
endmodule
'''
R['r26_option_members'] = r'''module top(input logic clk);
  bit [3:0] a;
  covergroup cg @(posedge clk);
    cp : coverpoint a;
    x : cross cp, a;
  endgroup
  cg c = new;
  string s;
  int w;
  initial begin
    c.option.comment = "A comment";             // legal
    c.cp.option.weight = 3;                     // legal
    cg::type_option.comment = "All cg";         // legal
    cg::cp::type_option.weight = 3;             // legal
    s = c.option.name;                          // legal
    w = c.cp.option.auto_bin_max;               // legal
    w = c.x.option.cross_num_print_missing;     // legal
    c.option.per_instance = 0;                  // error: definition only
    c.cp.option.auto_bin_max = 4;               // error: definition only
    cg::type_option.strobe = 0;                 // error: definition only
    w = c.cp.option.cross_num_print_missing;    // error: not a coverpoint member
    w = c.x.option.auto_bin_max;                // error: not a cross member
  end
endmodule
'''
R['r27_tolerance_bins'] = r'''module top(input logic clk);
  real r;
  bit [7:0] v;
  covergroup cg @(posedge clk);
    rp : coverpoint r {
      bins a2[] = { [1.0:3.0], 7.5, [8.5+/-0.1] };   // legal
      bins a3 = { [9.0+%-5.0] };                     // legal
    }
    vp : coverpoint v {
      bins t = { [100+/-5] };                        // legal
    }
  endgroup
  cg c = new;
endmodule
'''
R['r28_legal_transitions'] = r'''module top(input logic clk);
  bit [3:0] v;
  covergroup cg @(posedge clk);
    coverpoint v {
      bins t1 = (1 => 2 => 3);            // legal
    }
  endgroup
  covergroup cg2 @(posedge clk);
    coverpoint v {
      bins t2[] = (1,5 => 6,7);           // legal
      bins t3 = (3 [*3]);                 // legal
      bins t4 = (3 [-> 2] => 1);          // legal
      bins t5 = (1 => 3 [=2] => 4);       // legal
      bins sq = default sequence;         // legal
    }
  endgroup
  cg c = new;
  cg2 c2 = new;
endmodule
'''
R['r29_legal_cross_with'] = r'''module top(input logic clk);
  bit [3:0] a, b;
  covergroup cg @(posedge clk);
    cpa : coverpoint a;
    cpb : coverpoint b;
    x1 : cross cpa, cpb {
      bins eq = binsof(cpa) with (cpa == cpb);         // legal
    }
  endgroup
  covergroup cg2 @(posedge clk);
    cpa : coverpoint a;
    cpb : coverpoint b;
    x1 : cross cpa, cpb {
      bins eq2 = x1 with (cpa == cpb) matches 2;       // legal
      bins any = x1 with (cpa > cpb) matches $;        // legal
    }
  endgroup
  cg c = new;
  cg2 c2 = new;
endmodule
'''
R['r30_coverpoint_expression_rules'] = r'''interface ifc;
  logic [3:0] s;
endinterface
module top(input logic clk);
  bit [7:0] v;
  int g;
  virtual ifc vi;
  clocking cb @(posedge clk);
    input v;
  endclocking
  function automatic int f_ok(int x);
    return x + 1;
  endfunction
  function int f_static(int x);
    int count;
    count++;
    return x + count;
  endfunction
  function automatic int f_global(int x);
    return x + g;
  endfunction
  covergroup cg(int lim) @(posedge clk);
    coverpoint v {
      bins b1 = {[0:f_ok(lim)]};          // legal
      bins b2 = {[0:f_static(lim)]};      // error: function keeps state
      bins b3 = {[0:f_global(lim)]};      // error: reads a non-constant variable
      bins b4 = {[0:$urandom]};           // error: non-constant system function
      bins b5 = {[0:$clog2(16)]};         // legal: constant system function
    }
    cpi : coverpoint vi.s;                // legal: virtual interface access
    cpc : coverpoint cb.v;                // legal: clocking block signal
  endgroup
  cg c = new(3);
endmodule
'''
only = sys.argv[1:]
for rid, src in R.items():
    if only and rid not in only:
        continue
    d = f'{EV}/chapter-19/repro/{rid}'
    if not os.path.isdir(d):
        subprocess.run(COV + ['repro', '-c', '19', 'new', rid], check=True, stdout=subprocess.DEVNULL)
    with open(f'{d}/{rid}.sv', 'w', newline='\n') as fh:
        fh.write(src)
print(len(R), 'repros written')
