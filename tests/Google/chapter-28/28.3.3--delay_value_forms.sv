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
:name: delay_value_forms
:description: gate delays given as a real number, a time literal, a parameter and a parenthesized expression
:tags: 28.3.3 28.16
*/

// Checks in this file:
//   CHK1: a real number
//   CHK2: a time literal
//   CHK3: a parameter identifier without parentheses
//   CHK4: a constant expression in parentheses
//   CHK5: a real parameter and a parameter as rise and fall delays

module top;
  parameter P = 3;
  localparam real R = 1.5;
  wire o1, o2, o3, o4, o5, a, b;
  // CHK1
  and #2.5 g1(o1, a, b);
  // CHK2
  or #3ns g2(o2, a, b);
  // CHK3
  nor #P g3(o3, a, b);
  // CHK4
  xor #(P * 2) g4(o4, a, b);
  // CHK5
  nand #(R, P) g5(o5, a, b);
endmodule
