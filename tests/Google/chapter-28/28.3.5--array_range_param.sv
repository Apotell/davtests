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

/*
:name: array_range_param
:description: arrays of gate instances whose range bounds are parameter expressions, negative or nonzero
:tags: 28.3.5
*/

// Checks in this file:
//   CHK1: a range given by a parameter expression
//   CHK2: a negative left bound and an ascending range
//   CHK3: a descending range with no zero bound
//   CHK4: a negative literal left bound

module top #(parameter int N = 4);
  localparam int LO = -2;
  wire [N-1:0] o1, a1, b1;
  wire [3:0] o2, a2;
  wire [1:0] o3, a3;
  wire [3:0] o4, a4;
  // CHK1
  and ga[N-1:0](o1, a1, b1);  // GA
  // CHK2
  buf gb[LO:LO+3](o2, a2);  // GB
  // CHK3
  not gc[7:6](o3, a3);  // GC
  // CHK4
  buf gd[-1:2](o4, a4);  // GD
endmodule
