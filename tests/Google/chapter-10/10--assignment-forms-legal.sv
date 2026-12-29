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
:name: assignment_forms_legal
:description: legal Clause 10 forms: delays with a time unit, <= as an operator, assignment patterns, unpacked array concatenations and an alias of concatenated selects
:tags: 10.2 10.4.2 10.9.1 10.9.2 10.10 10.10.2 10.11
*/

module top;
  logic r, a, le;
  logic [3:0] p, q;
  wire sum;
  initial begin
    #1ns r = a;                          // 10.2: delay with a time unit
    r = #1ns a;
    r <= #1ns a;
  end
  assign #2.5ns sum = a;                 // 10.2
  initial le = (p <= q);                 // 10.4.2: <= in an expression is relational
  typedef struct {int x; int y;} st_t;
  st_t s_pos, s_name, s_def;
  initial begin
    s_pos = '{1, 2};                     // 10.9.2: by position
    s_name = '{y: 2, x: 1};              // 10.9.2: by member name
    s_def = '{default: 2};               // 10.9.2: default
  end
  int n[1:2][1:3] = '{2{'{3{5}}}};       // 10.9.1: one replication per dimension
  int ik[4] = '{1: 7, int: 1};           // 10.9.1: index key and type key
  int A3[1:3];
  int A9[1:9];
  int qi[$];
  string SA[2];
  string hello;
  initial begin
    A3 = {1, 2, 3};                      // 10.10: unpacked array concatenation
    A9 = {A3, 4, 5, A3, 6};              // 10.10: an array item gives its elements
    qi = {qi, 7};                        // 10.10: queue target
    SA = {hello, " world"};              // 10.10.2: braces with an unpacked target
  end
endmodule

module alias_ok(inout wire [31:0] A, inout wire [31:0] B);
  alias {A[7:0], A[15:8], A[23:16], A[31:24]} = B;  // 10.11: byte swap
endmodule
