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
:name: strength_highz_orders
:description: highz0 and highz1 in all four allowed orders on buf, not, three-state and n-input gates
:tags: 28.3.2 28.11
*/

// Checks in this file:
//   CHK1: (strength0, highz1)
//   CHK2: (strength1, highz0)
//   CHK3: (highz0, strength1)
//   CHK4: (highz1, strength0)

module top;
  wire o1, o2, o3, o4, o5, o6, o7, o8, a, b, en;
  // CHK1
  buf (pull0, highz1) h1(o1, a);
  bufif0 (weak0, highz1) h2(o2, a, en);
  // CHK2
  not (strong1, highz0) h3(o3, a);
  notif1 (supply1, highz0) h4(o4, a, en);
  // CHK3
  nand (highz0, weak1) h5(o5, a, b);
  bufif1 (highz0, pull1) h6(o6, a, en);
  // CHK4
  xnor (highz1, supply0) h7(o7, a, b);
  notif0 (highz1, weak0) h8(o8, a, en);
endmodule
