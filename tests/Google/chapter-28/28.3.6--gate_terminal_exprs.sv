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
:name: gate_terminal_exprs
:description: gate terminals connected to selects, operations, constants and variables
:tags: 28.3.6
*/

// Checks in this file:
//   CHK1: an output bit-select and two input operations
//   CHK2: two output bit-selects and an input variable
//   CHK3: a constant input and a 2-state variable input
//   CHK4: an enable expression

module top;
  wire [3:0] v;
  wire a, b, c, y;
  logic l;
  bit bt;
  // CHK1
  and g1(v[0], a & b, ~c);
  // CHK2
  buf g2(v[1], v[2], l);
  // CHK3
  nand g3(y, 1'b1, bt);
  // CHK4
  bufif1 g4(v[3], a, b | c);
endmodule
