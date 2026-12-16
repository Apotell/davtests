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
:name: three_state_terminal_exprs
:description: bufif and notif gates with constants, bit-selects and operations on their data and control inputs
:tags: 28.6 28.3.6
*/

// Checks in this file:
//   CHK1: bufif0 with a constant data input and a bit-select control
//   CHK2: bufif1 with operations on both inputs
//   CHK3: notif0 with a constant control
//   CHK4: notif1 with unary operations on both inputs

module top;
  wire [3:0] v;
  wire d, c1, c2;
  // CHK1
  bufif0 g0(v[0], 1'b1, v[3]);
  // CHK2
  bufif1 g1(v[1], d ^ c1, c1 & c2);
  // CHK3
  notif0 g2(v[2], d, 1'b0);
  // CHK4
  notif1 g3(v[3], ~d, !c2);
endmodule
