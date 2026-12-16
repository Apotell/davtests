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
:name: fig28_11_switch_network
:description: the switch networks of Figure 28-11, and the supply0 variant of Figure 28-15
:tags: 28.12.2 28.7 28.10
*/

// Checks in this file:
//   CHK1: Figure 28-11, upper configuration: nmos controlled by b = x, and a pullup
//   CHK2: Figure 28-11, lower configuration: a pulldown passed by a pmos controlled by g = x, and a
//         weak0 and gate on the output node
//   CHK3: Figure 28-15: the pulldown replaced by a supply0 net

module top;
  logic a = 1'b1, b = 1'bx, g = 1'bx, d = 1'b0;
  wire out, low;
  // CHK1
  nmos n1(out, a, b);
  pullup pu(out);
  // CHK2
  pmos p1(out, low, g);
  pulldown pd(low);
  and (strong1, weak0) a1(out, d, d);
endmodule

module fig28_15;
  logic a = 1'b1, b = 1'bx, g = 1'bx, d = 1'b0;
  wire out;
  // CHK3
  supply0 low;
  nmos n1(out, a, b);
  pullup pu(out);
  pmos p1(out, low, g);
  and (strong1, weak0) a1(out, d, d);
endmodule
