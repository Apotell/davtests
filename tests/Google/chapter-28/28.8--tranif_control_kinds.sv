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
:name: tranif_control_kinds
:description: tranif and rtranif control inputs given by 4-state nets, 4-state variables and a 2-state variable
:tags: 28.8
*/

// Checks in this file:
//   CHK1: 4-state nets as control inputs
//   CHK2: 4-state variables as control inputs
//   CHK3: a 2-state variable as a control input

module top;
  wire a, b;
  tri tc;
  wand wc;
  reg rg;
  logic [3:0] lv;
  int iv;
  // CHK1
  tranif1 n1(a, b, tc);
  tranif0 n2(a, b, wc);
  // CHK2
  rtranif1 v1(a, b, rg);
  rtranif0 v2(a, b, lv[2]);
  // CHK3
  tranif1 v3(a, b, iv[0]);
endmodule
