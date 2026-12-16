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
:name: gate_keyword_case
:description: AND and Nmos are user module names, not the gate keywords and and nmos
:tags: 28.3.1 5.6.2
*/

// Checks in this file:
//   CHK1: modules named AND and Nmos (keywords are lowercase only)
//   CHK2: AND and Nmos instances are module instances, not gates
//   CHK3: the lowercase keywords and and nmos begin gate declarations

// CHK1
module AND(output o, input a, b);
  assign o = a & b;
endmodule  // ENDAND

module Nmos(output o, input d, g);
  assign o = g ? d : 1'bz;
endmodule  // ENDNMOS

module top;
  wire o1, o2, o3, o4, a, b;
  // CHK2
  AND u1(o1, a, b);
  Nmos u2(o2, a, b);
  // CHK3
  and g1(o3, a, b);
  nmos g2(o4, a, b);
endmodule
