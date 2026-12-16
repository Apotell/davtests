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
:name: bidir_switches
:description: tran, rtran, tranif0, tranif1, rtranif0 and rtranif1 switches
:tags: 28.8
*/

// Checks in this file:
//   CHK1: LRM tranif1 t1 (inout1, inout2, control)
//   CHK2: tran and rtran
//   CHK3: control inputs: 4-state net, 4-state variable, 2-state variable
//   CHK4: rtran devices on bit-selects of a vector net
//   CHK5: one and two delays

module top;
  wire inout1, inout2, control;
  wire [3:0] bus;
  logic lc;
  bit bc;
  // CHK1
  tranif1 t1 (inout1, inout2, control);
  // CHK2
  tran tr (inout1, inout2);
  rtran rtr (inout1, inout2);
  // CHK3
  tranif0 t0 (inout1, inout2, lc);
  rtranif1 rt1 (inout1, inout2, bc);
  // CHK4
  rtran rb (bus[0], bus[1]);
  rtranif0 rt0 (bus[2], bus[3], control);
  // CHK5
  tranif1 #5 td1 (inout1, inout2, control);
  tranif0 #(5, 6) td2 (inout1, inout2, control);
endmodule
