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
:name: n_input_gate_list
:description: lists of n-input gate instances share strength and delay2, each with its own number of inputs
:tags: 28.3 28.4
*/

// Checks in this file:
//   CHK1: and list with strength and two delays, 2, 3 and 5 inputs
//   CHK2: xnor list with one delay, first instance unnamed
//   CHK3: or list with strength (weak1, weak0) and no delay

module top;
  wire o1, o2, o3, o4, o5, o6, o7, a, b, c, d, e;
  // CHK1
  and (supply0, pull1) #(2, 3) g1(o1, a, b), g2(o2, a, b, c), g3(o3, a, b, c, d, e);
  // CHK2
  xnor #1 (o4, a, b), x2(o5, c, d, e);
  // CHK3
  or (weak1, weak0) r1(o6, a, b), r2(o7, c, d);
endmodule
