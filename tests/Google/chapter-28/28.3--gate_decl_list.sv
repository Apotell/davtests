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
:name: gate_decl_list
:description: several instances of one gate type in one declaration share drive strength and delay
:tags: 28.3 28.3.4
*/

// Checks in this file:
//   CHK1: three nand instances in one declaration, the last one unnamed
//   CHK2: two nmos switches in one declaration with three delays
//   CHK3: two pullups with one strength

module top;
  wire o1, o2, o3, a, b, c;
  wire m1, m2, d, en;
  wire p1, p2;
  // CHK1
  nand (strong0, pull1) #2 x1(o1, a, b), x2(o2, b, c), (o3, a, c);
  // CHK2
  nmos #(1, 2, 3) n1(m1, d, en), n2(m2, d, en);
  // CHK3
  pullup (weak1) u1(p1), u2(p2);
endmodule
