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
:name: fig28_3_unequal_strengths
:description: Figure 28-3: pull1 with strong0 on a wire, and a supply1 driver on a trireg (large) net
:tags: 28.12.1 28.11
*/

// Checks in this file:
//   CHK1: Pu1 and St0 drivers on one wire
//   CHK2: a Su1 driver on a trireg net whose charge strength is large

module top;
  logic one = 1'b1, zero = 1'b0;
  // CHK1
  wire y1;
  buf (pull0, pull1) bp(y1, one);
  buf bs(y1, zero);
  // CHK2
  trireg (large) y2;
  assign (supply0, supply1) y2 = one;
endmodule
