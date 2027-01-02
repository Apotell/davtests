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

// Checkers instantiated in a fork block or in a procedure of another checker (IEEE 1800-2023 Sec 17.3).

checker c(bit a); endchecker
checker outer(bit a, untyped clk);
  always_ff @clk begin
    c i1(a);
  end
endchecker
module m;
  bit x;
  initial fork
    c inst(x);
  join
  initial begin
    c ok(x);
  end
endmodule

// Legal instances in an initial and in an always procedure, and outside any procedure (Sec 17.3, 16.14).
module m_proc(input logic clk);
  logic x;
  initial begin
    c p_init(x);
  end
  always @(posedge clk) begin
    c p_always(x);
  end
  c p_static(x);
endmodule

// The four ways to connect the formal arguments of a checker (Sec 17.3).
checker c_ports(logic a, logic b, logic clk, output bit o); endchecker
module m_conn(input logic clk);
  logic a, b;
  bit o1, o2, o3, o4;
  c_ports i_positional(a, b, clk, o1);
  c_ports i_explicit(.a(b), .b(a), .clk(clk), .o(o2));
  c_ports i_implicit(.a, .b, .clk, .o(o3));
  c_ports i_wildcard(.*, .o(o4));
endmodule

// A checker declared in each of the places Sec 17.2 lists (checker c above is in the compilation unit).
package p_places;
  checker c_pkg(logic x); endchecker
endpackage
interface i_places;
  logic a;
  checker c_ifc(logic x); endchecker
  c_ifc in_ifc(a);
endinterface
module m_places;
  logic a;
  checker c_mod(logic x);
    checker c_nested(logic y); endchecker
    c_nested in_checker(x);
  endchecker
  c_mod in_mod(a);
  if (1) begin : g
    checker c_gen(logic x); endchecker
    c_gen in_gen(a);
  end
endmodule
program g_places;
  logic a;
  checker c_prg(logic x); endchecker
  c_prg in_prg(a);
endprogram

// A checker of a package, made visible by an import (Sec 17.3).
module m_import;
  import p_places::c_pkg;
  logic a;
  c_pkg i_import(a);
endmodule

// .* can be given only once (Syntax 17-2, footnote 34).
module m_wildcard_twice(input logic clk);
  logic a, b;
  bit o;
  c_ports i_twice(.*, .*, .o(o));
endmodule

// A const cast or an automatic value cannot be the actual argument of a formal that is used in a
// continuous assignment (Sec 17.3).
checker c_assign(logic a);
  bit v;
  assign v = a;
endchecker
module m_const(input logic clk);
  logic x;
  c_assign i_plain(x);
  c_assign i_cast(const'(x));
  always @(posedge clk) begin
    automatic logic t = x;
    c_assign i_automatic(t);
  end
endmodule
