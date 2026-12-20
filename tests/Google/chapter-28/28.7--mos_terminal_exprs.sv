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
:name: mos_terminal_exprs
:description: nmos, pmos, rnmos and rpmos switches with operations, constants and bit-selects on their inputs
:tags: 28.7 28.3.6
*/

// Checks in this file:
//   CHK1: an nmos list with operation and constant inputs, one delay
//   CHK2: pmos with an operation control
//   CHK3: rnmos and rpmos with bit-select data and control

module top;
  wire [3:0] v;
  wire d, c;
  // CHK1
  nmos #1 m1(v[0], d & c, ~c), m2(v[1], 1'b1, c);
  // CHK2
  pmos p1(v[2], d, c | d);
  // CHK3
  rnmos r1(v[3], v[0], v[1]);
  rpmos r2(v[2], v[1], v[0]);
endmodule
