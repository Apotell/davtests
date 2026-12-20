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
:name: gate_n_input
:description: and, nand, nor, or, xor and xnor gates with two or more inputs
:tags: 28.4
*/

// Checks in this file:
//   CHK1: LRM and a1 (out, in1, in2)
//   CHK2: three, four and five inputs
//   CHK3: zero, one and two delays

module top;
  wire out, in1, in2, in3, in4, in5;
  // CHK1
  and a1 (out, in1, in2);
  // CHK2
  nand na3 (out, in1, in2, in3);
  nor no4 (out, in1, in2, in3, in4);
  or or5 (out, in1, in2, in3, in4, in5);
  // CHK3
  xor #4 xo (out, in1, in2);
  xnor #(5, 6) xn (out, in1, in2);
endmodule
