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
:name: strength_all_levels
:description: every pair of a strength0 level and a strength1 level on n-input gates
:tags: 28.3.2 28.11
*/

// Checks in this file:
//   CHK1: supply0 and strong0 with each strength1, strength0 written first
//   CHK2: pull0 and weak0 with each strength1, strength1 written first

module top;
  wire [15:0] o;
  wire a, b;
  // CHK1
  and (supply0, supply1) g00(o[0], a, b);
  and (supply0, strong1) g01(o[1], a, b);
  and (supply0, pull1) g02(o[2], a, b);
  and (supply0, weak1) g03(o[3], a, b);
  nand (strong0, supply1) g10(o[4], a, b);
  nand (strong0, strong1) g11(o[5], a, b);
  nand (strong0, pull1) g12(o[6], a, b);
  nand (strong0, weak1) g13(o[7], a, b);
  // CHK2
  or (supply1, pull0) g20(o[8], a, b);
  or (strong1, pull0) g21(o[9], a, b);
  or (pull1, pull0) g22(o[10], a, b);
  or (weak1, pull0) g23(o[11], a, b);
  nor (supply1, weak0) g30(o[12], a, b);
  nor (strong1, weak0) g31(o[13], a, b);
  nor (pull1, weak0) g32(o[14], a, b);
  nor (weak1, weak0) g33(o[15], a, b);
endmodule
