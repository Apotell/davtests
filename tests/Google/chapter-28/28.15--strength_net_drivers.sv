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
:name: strength_net_drivers
:description: gates and continuous assignments driving tri0, tri1, supply0 and supply1 nets
:tags: 28.15 28.15.1 28.15.3 10.3.4
*/

// Checks in this file:
//   CHK1: drivers of tri0 and tri1 nets
//   CHK2: drivers of supply0 and supply1 nets

module top;
  logic a = 1'b1, b = 1'b0;
  tri0 pd;
  tri1 pu;
  supply0 gnd;
  supply1 vdd;
  // CHK1
  buf (weak0, weak1) bw(pd, a);
  assign (strong0, strong1) pu = b;
  // CHK2
  and g(gnd, a, b);
  assign vdd = a;
endmodule
