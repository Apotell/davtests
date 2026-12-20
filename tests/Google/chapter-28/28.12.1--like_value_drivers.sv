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
:name: like_value_drivers
:description: drivers of like value and different strengths, and identical drivers, on wires
:tags: 28.12.1
*/

// Checks in this file:
//   CHK1: like value, different strengths: We1, Pu1 and St1
//   CHK2: identical continuous assignments: Pu0 and Pu0
//   CHK3: identical gates: We1 and We1

module top;
  logic one = 1'b1;
  wire w1, w2, w3;
  // CHK1
  assign (weak0, weak1) w1 = 1'b1;
  assign (pull0, pull1) w1 = 1'b1;
  assign (strong0, strong1) w1 = 1'b1;
  // CHK2
  assign (pull0, pull1) w2 = 1'b0;
  assign (pull0, pull1) w2 = 1'b0;
  // CHK3
  buf (weak0, weak1) g1(w3, one), g2(w3, one);
endmodule
