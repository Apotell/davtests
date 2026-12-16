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
:name: supply_net_ports
:description: supply0 and supply1 nets as ports and as connections to instances
:tags: 28.15.3 6.6.6 23.2.2 28.7
*/

// Checks in this file:
//   CHK1: supply ports
//   CHK2: supply nets connected by the parent

module inv (input supply1 vdd, input supply0 gnd, input a, output y);
  // CHK1
  pmos p(y, vdd, a);
  nmos n(y, gnd, a);
endmodule

module top;
  // CHK2
  supply1 pwr;
  supply0 gnd;
  wire a, y;
  inv i(.vdd(pwr), .gnd(gnd), .a(a), .y(y));
endmodule
