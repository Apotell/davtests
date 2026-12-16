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
:name: assign_delay_forms
:description: continuous assignment delays with one, two and three values, min:typ:max values and a strength
:tags: 28.16 28.16.1 10.3.3
*/

// Checks in this file:
//   CHK1: one, two and three delays
//   CHK2: min:typ:max values
//   CHK3: parameter values on a vector
//   CHK4: a drive strength and a delay

module top;
  parameter D = 4;
  wire a, b;
  wire w1, w2, w3, w4, w6;
  wire [3:0] v5;
  // CHK1
  assign #3 w1 = a;
  assign #(1, 2) w2 = a;
  assign #(1, 2, 3) w3 = b;
  // CHK2
  assign #(1:2:3, 4:5:6, 7:8:9) w4 = a & b;
  // CHK3
  assign #(D, D) v5 = {a, b, a, b};
  // CHK4
  assign (weak0, weak1) #(5, 6) w6 = b;
endmodule
