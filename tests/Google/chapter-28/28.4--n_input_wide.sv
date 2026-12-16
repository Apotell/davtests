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
:name: n_input_wide
:description: each of the six n-input gates with eight inputs, and the same delay on a two- and an eight-input gate
:tags: 28.4
*/

// Checks in this file:
//   CHK1: the six n-input gates with eight inputs and the delay (2, 3)
//   CHK2: a two-input and gate with the same delay

module top;
  wire o1, o2, o3, o4, o5, o6, o7;
  wire [7:0] i;
  // CHK1
  and #(2, 3) w_and(o1, i[0], i[1], i[2], i[3], i[4], i[5], i[6], i[7]);
  nand #(2, 3) w_nand(o2, i[0], i[1], i[2], i[3], i[4], i[5], i[6], i[7]);
  or #(2, 3) w_or(o3, i[0], i[1], i[2], i[3], i[4], i[5], i[6], i[7]);
  nor #(2, 3) w_nor(o4, i[0], i[1], i[2], i[3], i[4], i[5], i[6], i[7]);
  xor #(2, 3) w_xor(o5, i[0], i[1], i[2], i[3], i[4], i[5], i[6], i[7]);
  xnor #(2, 3) w_xnor(o6, i[0], i[1], i[2], i[3], i[4], i[5], i[6], i[7]);
  // CHK2
  and #(2, 3) n_and(o7, i[0], i[1]);
endmodule
