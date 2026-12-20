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
:name: mos_pass_strengths
:description: nmos, pmos and cmos switches passing strong, pull, weak and small charge data signals
:tags: 28.13 28.7 28.9
*/

// Checks in this file:
//   CHK1: St1 through cmos, Pu1 through nmos, We0 through pmos
//   CHK2: a small charge through nmos

module top;
  logic one = 1'b1, zero = 1'b0, en = 1'b1, enb = 1'b0;
  wire dst, dpu, dwe, o1, o2, o3, o4;
  // CHK1
  buf ds(dst, one);
  buf (pull0, pull1) dp(dpu, one);
  buf (weak0, weak1) dw(dwe, zero);
  cmos c1(o1, dst, en, enb);
  nmos n1(o2, dpu, en);
  pmos p1(o3, dwe, enb);
  // CHK2
  trireg (small) cap;
  nmos n2(o4, cap, en);
endmodule
