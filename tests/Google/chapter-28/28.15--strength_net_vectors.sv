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
:name: strength_net_vectors
:description: vector, signed and list declarations of tri0, tri1, supply0 and supply1 nets
:tags: 28.15 6.6.5 6.6.6
*/

// Checks in this file:
//   CHK1: tri0 and tri1 vectors
//   CHK2: supply0 and supply1 declaration lists

module top;
  // CHK1
  tri0 [7:0] pd_bus;
  tri1 signed [3:0] pu_bus;
  // CHK2
  supply0 [1:0] gnd2, gnd3;
  supply1 vdd_a, vdd_b;
endmodule
