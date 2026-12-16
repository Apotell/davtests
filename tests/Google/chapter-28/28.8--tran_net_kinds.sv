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
:name: tran_net_kinds
:description: bidirectional switches between nets of different built-in net types
:tags: 28.8
*/

// Checks in this file:
//   CHK1: tran between tri0 and tri1 nets
//   CHK2: rtran between wand and wor nets
//   CHK3: tranif1 between a trireg and a wire
//   CHK4: rtranif0 on a supply0 net

module top;
  tri0 t0;
  tri1 t1;
  wand wa;
  wor wo;
  trireg tr;
  supply0 g;
  wire w, en;
  // CHK1
  tran x1(t0, t1);
  // CHK2
  rtran x2(wa, wo);
  // CHK3
  tranif1 x3(tr, w, en);
  // CHK4
  rtranif0 x4(g, w, en);
endmodule
