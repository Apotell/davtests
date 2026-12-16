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
:name: array_conn_widths
:description: array terminals given by part-selects, concatenations and expressions shared by every instance
:tags: 28.3.6 28.3.5
*/

// Checks in this file:
//   CHK1: part-select output, concatenation input, scalar enable shared by every instance
//   CHK2: concatenation output, a bit-select input shared by every instance
//   CHK3: ascending range, part-selects and a 2-bit enable, one bit per instance

module top;
  wire [7:0] o8, a8;
  wire [3:0] a4;
  wire [1:0] e2;
  wire x, y, en;
  // CHK1
  bufif1 b[3:0](o8[7:4], {a4[0], a4[1], a4[2], a4[3]}, en);
  // CHK2
  not n[1:0]({x, y}, a8[0]);
  // CHK3
  notif0 f[0:1](o8[1:0], a8[3:2], e2);
endmodule
