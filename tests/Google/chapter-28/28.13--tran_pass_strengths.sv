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
:name: tran_pass_strengths
:description: tran, tranif1 and tranif0 switches passing pull, weak and large charge signals
:tags: 28.13 28.8
*/

// Checks in this file:
//   CHK1: Pu1 across tran
//   CHK2: We0 across tranif1
//   CHK3: a large charge across tranif0

module top;
  logic one = 1'b1, zero = 1'b0, en = 1'b1, enb = 1'b0;
  wire a, b, c, d, e;
  // CHK1
  buf (pull0, pull1) dp(a, one);
  tran t1(a, b);
  // CHK2
  buf (weak0, weak1) dw(c, zero);
  tranif1 t2(c, d, en);
  // CHK3
  trireg (large) cap;
  tranif0 t3(cap, e, enb);
endmodule
