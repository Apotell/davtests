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
:name: n_output_gate_list
:description: lists of buf/not instances share strength and delay2, each with its own number of outputs
:tags: 28.3 28.5
*/

// Checks in this file:
//   CHK1: buf list with strength (strong0, weak1) and two delays, 1, 2 and 3 outputs
//   CHK2: not list with one delay, first instance unnamed

module top;
  wire o1, o2, o3, o4, o5, o6, q1, q2, q3, q4, a, b;
  // CHK1
  buf (strong0, weak1) #(1, 2) b1(o1, a), b2(o2, o3, a), b3(o4, o5, o6, b);
  // CHK2
  not #3 (q1, b), n2(q2, q3, q4, a);
endmodule
