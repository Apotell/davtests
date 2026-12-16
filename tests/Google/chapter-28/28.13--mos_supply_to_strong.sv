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
:name: mos_supply_to_strong
:description: nmos, pmos and cmos switches whose data inputs are supply0 and supply1 nets
:tags: 28.13 28.7 28.9
*/

// Checks in this file:
//   CHK1: Su1 from vdd through nmos and cmos
//   CHK2: Su0 from gnd through pmos and nmos

module top;
  supply1 vdd;
  supply0 gnd;
  logic en = 1'b1, enb = 1'b0;
  wire o1, o2, o3, o4;
  // CHK1
  nmos n1(o1, vdd, en);
  cmos c1(o2, vdd, en, enb);
  // CHK2
  pmos p1(o3, gnd, enb);
  nmos n2(o4, gnd, en);
endmodule
