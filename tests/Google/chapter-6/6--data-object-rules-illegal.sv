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
:name: data_object_rules_illegal
:description: declarations and uses of nets, variables, chandles, enums, parameters, type references and casts that break a rule of Clause 6
:should_fail_because: each marked line breaks a "shall" or "is an error" rule of Clause 6
:tags: 6.5 6.6.7 6.9.1 6.14 6.18 6.19 6.20.2 6.23 6.24.1
*/

typedef struct {real r; bit b;} T;
function automatic T res_one(input T d);
  return d;
endfunction
nettype T one_res_nt with res_one;       // 6.6.7: the argument is not a dynamic array of T

module child(output logic o);
endmodule

module sub;
  int x;
  parameter int P = 1;
endmodule

module top;
  int init_v = 0;
  assign init_v = 1;                     // 6.5: initializer and continuous assignment
  logic out_v;
  child u_child(.o(out_v));
  assign out_v = 1'b0;                   // 6.5: variable connected to an output port
  logic [1'bx:0] xr;                     // 6.9.1: x bit in a range bound
  chandle ch, ch2;
  int ci;
  assign ch2 = ch;                       // 6.14: chandle in a continuous assignment
  initial begin
    ci = ch;                             // 6.14: chandle assigned to an int
    @(ch);                               // 6.14: chandle in an event expression
  end
  enum {da = 0, db = 7, dc, dd = 8} dup_e;  // 6.19: dc and dd are both 8
  enum bit [0:0] {ra, rb, rc} range_e;      // 6.19: rc needs 2 bits
  enum bit [3:0] {va = 20} val_e;           // 6.19: 20 does not fit in 4 bits
  sub u_sub();
  parameter int hp = u_sub.P;            // 6.20.2: hierarchical name in a parameter value
  int dq[$];
  var type(u_sub.x) tv1;                 // 6.23: hierarchical reference in a type operator
  var type(dq[0]) tv2;                   // 6.23: element of a dynamic object in a type operator
  logic [7:0] cv;
  localparam int NEG = -1;
  initial begin
    cv = 0'(cv);                         // 6.24.1: zero size cast
    cv = NEG'(cv);                       // 6.24.1: negative size cast
  end
  typedef enum fwd_t;                    // 6.18: never defined in this scope
endmodule
