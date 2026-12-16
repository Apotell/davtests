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
:name: cmos_terminal_exprs
:description: cmos with complementary controls, an rcmos list with min:typ:max delays, and rcmos as rnmos plus rpmos
:tags: 28.9
*/

// Checks in this file:
//   CHK1: cmos with complementary controls c and ~c
//   CHK2: an rcmos list with two min:typ:max delays
//   CHK3: rcmos and the equivalent rnmos and rpmos pair

module top;
  wire [3:0] v;
  wire d, c, w, nctl, pctl;
  // CHK1
  cmos c1(v[0], d, c, ~c);
  // CHK2
  rcmos #(1:2:3, 4:5:6) r1(v[1], d, v[2], v[3]), r2(v[2], d, c, v[0]);
  // CHK3
  rcmos (w, d, nctl, pctl);
  rnmos (w, d, nctl);
  rpmos (w, d, pctl);
endmodule
