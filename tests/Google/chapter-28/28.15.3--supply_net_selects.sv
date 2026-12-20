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
:name: supply_net_selects
:description: bits and parts of supply0 and supply1 vectors used as gate and assignment inputs
:tags: 28.15.3 6.6.6 28.4 28.6
*/

// Checks in this file:
//   CHK1: bit-selects of supply vectors as gate inputs
//   CHK2: a part-select of a supply vector in an assignment

module top;
  supply1 [3:0] vbus;
  supply0 [1:0] gbus;
  wire o1, o2;
  wire [1:0] o3;
  // CHK1
  and g1(o1, vbus[3], vbus[0]);
  bufif1 g2(o2, gbus[1], vbus[2]);
  // CHK2
  assign o3 = vbus[2:1];
endmodule
