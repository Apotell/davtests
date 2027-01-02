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
/*
:name: module_rules_illegal
:description: port connections, hierarchical names, declarations and parameter overrides that break a Clause 23 rule
:should_fail_because: each marked line breaks a "shall" or "illegal" rule of Clause 23
:tags: 23.2.2.1 23.3.2.2 23.3.2.3 23.3.2.4 23.3.3.2 23.3.3.5 23.5 23.6 23.9 23.10 23.10.1 23.10.2.2 23.11
*/

module sub(input logic [3:0] a, output logic [3:0] y);
  assign y = a;
endmodule
module dsub(input logic d = 1'b0);
endmodule
module rsub(ref logic [7:0] r);
endmodule
module asub(input var int p [4]);
endmodule
module isub(a[1:0]);
  input [3:0] a;
endmodule
module psub #(parameter P = 1) ();
  localparam LP = 2;
endmodule
checker chk(logic clk);
  logic inner;
endchecker
interface itf;
endinterface
module bm;
endmodule

module unknown_port;
  logic [3:0] s, t;
  sub u(.a(s), .nosuch(t), .y()); // 23.3.2.2: no port nosuch
endmodule
module port_twice;
  logic [3:0] s, t;
  sub u(.a(s), .a(t), .y()); // 23.3.2.2: port a connected twice
endmodule
module dot_name_undeclared;
  dsub u(.d); // 23.3.2.3: no d declared, even though the port has a default
endmodule
module dot_name_type;
  int a;
  logic [3:0] y;
  sub u(.a, .y); // 23.3.2.3: int a is not equivalent to logic [3:0]
endmodule
module dot_star_type;
  int a;
  logic [3:0] y;
  sub u(.*); // 23.3.2.4: int a is not equivalent to logic [3:0]
endmodule
module output_var_cont;
  logic [3:0] s, v;
  sub u(.a(s), .y(v));
  assign v = 4'h1; // 23.3.3.2: v is connected to an output port
endmodule
module output_var_proc;
  logic [3:0] s, v;
  sub u(.a(s), .y(v));
  initial v = 4'h2; // 23.3.3.2: v is connected to an output port
endmodule
module ref_type;
  int i;
  rsub u(.r(i)); // 23.3.3.2: int is not equivalent to logic [7:0]
endmodule
module unpacked_size;
  int a3 [3];
  asub u(.p(a3)); // 23.3.3.5: dimension size 3 vs 4
endmodule
module unpacked_dims;
  int a2 [2][2];
  asub u(.p(a2)); // 23.3.3.5: two unpacked dimensions vs one
endmodule
extern module ext(input logic a, output logic b);
module ext(input logic a, output logic [1:0] b); // 23.5: b differs from the extern declaration
endmodule
module automatic_ref;
  task automatic tk;
    int loc;
    loc = 1;
  endtask
  initial $display(automatic_ref.tk.loc); // 23.6: loc is in an automatic task
endmodule
module checker_ref;
  logic clk;
  chk ci(clk);
  initial $display(ci.inner); // 23.6: hierarchical reference into a checker
endmodule
module instance_select;
  logic [3:0] s;
  sub arr[0:3] (.a(s), .y());
  initial $display(arr[5].y); // 23.6: 5 is not an index of arr
endmodule
module task_as_variable;
  logic n;
  task n; // 23.9: task named as a variable
  endtask
endmodule
module gate_as_net;
  wire w, i1;
  and w(w, i1, i1); // 23.9: gate instance named as its output net
endmodule
module local_override;
  psub #(.LP(3)) u(); // 23.10: LP is a local parameter
endmodule
module unknown_parameter;
  psub #(.NOPE(3)) u(); // 23.10.2.2: psub has no parameter NOPE
endmodule
module defparam_variable;
  int v;
  psub u();
  defparam u.P = v; // 23.10.1: v is not a constant expression
endmodule
bind itf bm bm_i(); // 23.11: a module bound into an interface
module implicit_port_named;
  logic [1:0] s;
  isub u(.a(s)); // 23.2.2.1: named connection to the implicit port a[1:0]
endmodule
