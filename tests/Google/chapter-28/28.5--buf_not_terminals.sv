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
:name: buf_not_terminals
:description: buf and not gates with outputs on bit-selects and expression inputs; the last terminal is the input
:tags: 28.5
*/

// Checks in this file:
//   CHK1: buf with four outputs on bit-selects and an operation as its input
//   CHK2: not with a strength, two delays, two outputs and an operation input
//   CHK3: not with three terminals: two outputs, then the input

module top;
  wire [3:0] v;
  wire a, b, x, y, z;
  // CHK1
  buf b4(v[0], v[1], v[2], v[3], a & b);
  // CHK2
  not (pull0, pull1) #(1, 2) n2(x, y, ~a);
  // CHK3
  not n3(z, x, y);
endmodule
