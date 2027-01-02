/*
 Copyright 2020 Apotell

 Licensed under the Apache License, Version 2.0 (the "License");
 you may not use this file except in compliance with the License.
 You may obtain a copy of the License at

 http://www.apache.org/licenses/LICENSE-2.0

 Unless required by applicable law or agreed to in writing, software
 distributed under the License is distributed on an "AS IS" BASIS,
 WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 See the License for the specific language governing permissions and
 limitations under the License.
*/

// IEEE 1800-2023 Sec 17.2 and 17.7.1: illegal items in a checker.
checker ck(input logic clk, input logic in1, output logic out1);
  bit v;
  always_ff @(posedge clk) begin
    v = in1;
    v <= in1;
  end
  always_comb in1 = 1'b0;
  assign out1 = v;
endchecker

module top(input logic clk, a);
  logic o;
  ck c1(clk, a, o);
endmodule

checker ck_free(input logic clk, input logic in1);
  rand bit fr;
  assign fr = in1;
  always_ff @(posedge clk) fr <= in1;
endchecker

// Directions of formal arguments (Sec 17.2): d1 is the first argument, i2 follows an input; o2 and o3
// follow an output and have no direction of their own.
checker ck_dir(logic d1, input logic i1, logic i2, output bit o1, bit o2, o3);
endchecker

// Types a formal argument can have (Sec 17.2, 16.12.18, 16.6).
checker ck_types(property pr, sequence sq, event ev, untyped un, logic [3:0] vec, int num);
endchecker

// Sec 16.6 excludes chandle.
checker ck_chandle(logic clk, chandle h);
endchecker

// Procedures a checker can contain (Sec 17.5).
checker ck_proc(logic clk, logic a);
  bit v, w, x;
  initial a1: assert property (@(posedge clk) a);
  always_comb v = a;
  always_latch if (a) w <= a;
  always_ff @(posedge clk) x <= a;
  final a2: assert (a);
endchecker

// Sec 17.5 does not list the plain always procedure.
checker ck_always(logic clk, logic a);
  bit v;
  always @(posedge clk) v <= a;
endchecker

// What is illegal in a checker is illegal in its generate blocks too (Sec 17.2, footnote 6).
checker ck_generate(logic clk, logic a);
  bit v;
  if (1) begin : g
    always_ff @(posedge clk) v = a;
  end
endchecker

// Default value of an input, initial values of outputs (Sec 17.2).
checker ck_default(logic clk, logic en = 1'b1, output int ctr = 5, output bit b = 1'b0);
endchecker

// Names are resolved from the scope of the declaration, not of the instance (Sec 17.2).
logic sig_unit;
checker ck_scope(logic clk);
  a1: assert property (@(posedge clk) sig_unit);
  a2: assert property (@(posedge clk) sig_module);
endchecker
module m_scope(input logic clk);
  logic sig_unit, sig_module;
  ck_scope i_scope(clk);
endmodule

// Context value functions as default values (Sec 17.4).
checker ck_context(logic sig, event clock = $inferred_clock, logic reset = $inferred_disable);
endchecker

// A final procedure can hold what one in a module can (Sec 17.5).
checker ck_final(logic a);
  int n;
  final begin
    n = 1;
    if (a) $display("n = %0d", n);
    for (int i = 0; i < 2; i++) n = n + i;
  end
endchecker

// Arguments of the functions called in a checker (Sec 17.8): only const ref is legal here.
checker ck_function(logic clk);
  bit q, v, w, x;
  function automatic bit f_inout(inout bit i); return i; endfunction
  function automatic bit f_ref(ref bit i); return i; endfunction
  function automatic bit f_const_ref(const ref bit i); return i; endfunction
  always_ff @(posedge clk) v <= f_inout(q);
  always_ff @(posedge clk) w <= f_ref(q);
  always_ff @(posedge clk) x <= f_const_ref(q);
endchecker

// Illegal with the actual argument of i_sequence, which is not an expression (Sec 17.3).
checker ck_flatten(untyped u);
  bit v;
  assign v = u;
endchecker
module m_flatten;
  logic a, b;
  ck_flatten i_expression(a);
  ck_flatten i_sequence(a ##1 b);
endmodule

// A generate block can hold any element of a checker body (Sec 17.2).
checker ck_body(logic clk, logic a, logic b);
  if (1) begin : g
    let both(x, y) = x && y;
    sequence s; a ##1 b; endsequence
    property p; @(posedge clk) s |=> b; endproperty
    function automatic bit inv(logic i); return !i; endfunction
    bit v, w, x, y;
    covergroup cg @(posedge clk); coverpoint a; endgroup
    cg cg_i = new();
    d1: assert #0 (both(a, b));
    a1: assert property (p);
    assign v = inv(a);
    initial @(posedge clk);
    always_comb w = a | b;
    always_latch if (a) y <= b;
    always_ff @(posedge clk) x <= b;
    final $display("end");
    checker c_inner(logic z); endchecker
  end
endchecker
checker ck_gen_clocking(logic clk, logic a);
  if (1) begin : g
    default clocking cb @(posedge clk); endclocking
    a1: assert property (a);
  end
endchecker
checker ck_gen_disable(logic clk, logic a, logic rst);
  if (1) begin : g
    default disable iff rst;
    a1: assert property (@(posedge clk) a);
  end
endchecker

// The clock context is inherited from the scope of the declaration (Sec 17.2).
module m_inherit(input logic clk1, clk2, a);
  default clocking dc1 @(posedge clk1); endclocking
  checker ck_inherits(logic x);
    a1: assert property (x);
  endchecker
  checker ck_redefines(logic x);
    default clocking dc2 @(posedge clk2); endclocking
    a1: assert property (x);
  endchecker
  ck_inherits i1(a);
  ck_redefines i2(a);
endmodule

// Formal arguments without a type (Sec 17.2): a is the first argument, every other one takes the type
// of the argument before it.
checker ck_infer(a, b, sequence s1, s2, property p1, p2, bit b1, b2, logic [3:0] v1, v2);
endchecker

// With a direction the type cannot be left out, and an output has to have a data type (Sec 17.2).
checker ck_no_type(
    input logic clk,
    input a,
    output b);
endchecker
checker ck_output_type(
    output untyped o1,
    output sequence o2,
    output property o3);
endchecker

// What an initial procedure of a checker can hold (Sec 17.5), and what it cannot: a delay, and an
// assignment to a checker variable (Sec 17.7.1).
checker ck_initial(logic clk, logic a);
  bit v, w = 1'b1;
  initial begin
    let same(x) = x;
    i1: assert (same(a));
    i2: assert #0 (a);
    @(posedge clk);
    i3: assert property (@(posedge clk) a);
  end
  initial #5;
  initial v = 1'b0;
endchecker

// A covergroup of a checker samples formal arguments and checker variables (Sec 17.6). An instance in a
// procedure is illegal, and so is a const actual argument for a sampled formal.
checker ck_cover(logic clk, logic a);
  bit v;
  covergroup cg @(posedge clk);
    cp_a: coverpoint a;
    cp_v: coverpoint v;
  endgroup
  cg cg_ok = new();
  always_ff @(posedge clk) begin
    static cg cg_bad = new();
    v <= a;
  end
endchecker
module m_cover(input logic clk);
  logic x;
  ck_cover i_variable(clk, x);
  ck_cover i_const(clk, const'(x));
endmodule

// Elements of the enclosing scope a checker cannot use (Sec 17.2); the static variable sv is legal.
module m_enclosing(input logic clk);
  class C;
    int x;
  endclass
  C h = new;
  int da[];
  int sv;
  initial
    fork : f
      int fv;
    join
  checker ck_enclosing(logic clk);
    int s, t, u, v;
    always_ff @(posedge clk) s <= sv;
    always_ff @(posedge clk) t <= da[0];
    always_ff @(posedge clk) u <= h.x;
    always_ff @(posedge clk) v <= f.fv;
  endchecker
  ck_enclosing i1(clk);
endmodule

// A checker variable cannot be used by its hierarchical name in an assignment (Sec 17.7.1).
checker ck_variable(logic clk);
  bit a;
  always_ff @(posedge clk) a <= !a;
endchecker
module m_hierarchical(input logic clk);
  bit y;
  ck_variable my_check(clk);
  wire x = my_check.a;
  always @(posedge clk) my_check.a = y;
endmodule
