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
:name: inout_terminal_selects
:description: bidirectional switch terminals connected to bit-selects of vector nets, and an array of tranif1
:tags: 28.3.6 28.8
*/

// Checks in this file:
//   CHK1: rtran between two bit-selects of a vector net
//   CHK2: tran between a bit-select and a scalar net
//   CHK3: rtranif0 with a bit-select enable
//   CHK4: an array of tranif1 on 2-bit vectors

module top;
  wire [3:0] v;
  wire [1:0] p, q;
  wire w, en;
  // CHK1
  rtran r1(v[0], v[1]);
  // CHK2
  tran t1(v[2], w);
  // CHK3
  rtranif0 r2(v[3], w, v[0]);
  // CHK4
  tranif1 ta[1:0](p, q, en);
endmodule
