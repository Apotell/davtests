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
:name: rmos_drive_inputs
:description: rnmos and rpmos switches whose data inputs carry each driving strength and high impedance
:tags: 28.14 28.7
*/

// Checks in this file:
//   CHK1: supply and strong drive into rnmos
//   CHK2: pull and weak drive into rpmos
//   CHK3: high impedance (an undriven wire) into rnmos

module top;
  supply1 vdd;
  logic one = 1'b1, en = 1'b1, enb = 1'b0;
  wire dst, dpu, dwe, dz, o1, o2, o3, o4, o5;
  buf ds(dst, one);
  buf (pull0, pull1) dp(dpu, one);
  buf (weak0, weak1) dw(dwe, one);
  // CHK1
  rnmos r1(o1, vdd, en);
  rnmos r2(o2, dst, en);
  // CHK2
  rpmos r3(o3, dpu, enb);
  rpmos r4(o4, dwe, enb);
  // CHK3
  rnmos r5(o5, dz, en);
endmodule
