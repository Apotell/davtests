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
:name: assign_strength_levels
:description: every strength0 and strength1 level, and all four highz forms, on continuous assignments
:tags: 28.11 10.3.4
*/

// Checks in this file:
//   CHK1: each driving strength0 and strength1 level on continuous assignments
//   CHK2: highz0 and highz1 in the four allowed orders

module top;
  wire a;
  wire s1, s2, s3, s4, h1, h2, h3, h4;
  // CHK1
  assign (supply0, weak1) s1 = a;
  assign (strong0, pull1) s2 = a;
  assign (pull0, strong1) s3 = a;
  assign (weak0, supply1) s4 = a;
  // CHK2
  assign (highz0, weak1) h1 = a;
  assign (supply1, highz0) h2 = a;
  assign (strong0, highz1) h3 = a;
  assign (highz1, weak0) h4 = a;
endmodule
