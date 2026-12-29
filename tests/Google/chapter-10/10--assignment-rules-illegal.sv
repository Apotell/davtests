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
:name: assignment_rules_illegal
:description: declarations and assignments that break a rule of Clause 10
:should_fail_because: each marked line breaks a "shall", "illegal", "error" or "not allowed" rule of Clause 10
:tags: 10.3 10.3.1 10.3.2 10.4.2 10.9 10.9.1 10.9.2 10.10 10.11
*/

class C;
endclass

module top;
  wire a, b;
  wire vectored v_nopk;                  // 10.3: vectored without a packed dimension
  wire scalared s_nopk;                  // 10.3: scalared without a packed dimension
  wire nd = a;
  wire nd = b;                           // 10.3.1: second net declaration assignment
  assign late_v = a;                     // 10.3.2: variable declared after the assignment
  logic late_v;
  int dyn[];
  int que[$];
  int ix;
  initial begin
    dyn[0] <= 1;                         // 10.4.2: nonblocking to a dynamic array element
    que[0] <= 1;                         // 10.4.2: nonblocking to a queue element
  end
  localparam int LP[2] = '{ix, 1};       // 10.9: constant pattern with a variable member
  int sq[2][2] = '{1, 2, 3, 4};          // 10.9.1: braces do not match the dimensions
  C h;
  int dc[2] = '{default: h};             // 10.9.1: default value not castable to int
  int nc[3] = '{0: 1, 1: 2};             // 10.9.1: element 2 not covered
  typedef struct {int x; int y;} st_t;
  st_t s_miss = '{x: 1};                 // 10.9.2: member y not covered
  typedef struct {int a; struct {int b;} n;} nst_t;
  nst_t s_sub = '{a: 1, b: 2};           // 10.9.2: b is not a top-level member
  st_t s_cast = '{x: h, y: 1};           // 10.9.2: value not castable to int
  int ua[2];
  string str;
  int ua3[1:3];
  initial begin
    ua = {1, str};                       // 10.10: item not assignment compatible with int
    ua3 = {1, 2};                        // 10.10: two elements for a three-element target
  end
endmodule

module alias_top(inout wire [7:0] w8, inout wire [3:0] w4, inout wire [7:0] x8, inout wire [7:0] y8);
  alias w8 = w4;                         // 10.11: members of different sizes
  alias x8 = y8;
  alias y8 = x8;                         // 10.11: the same alias specified twice
endmodule
