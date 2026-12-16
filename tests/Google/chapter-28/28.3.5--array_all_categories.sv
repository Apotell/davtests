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
:name: array_all_categories
:description: arrays of instances of xor, notif1, pullup, rnmos, cmos and tranif0, with strength and delay
:tags: 28.3.5 28.3.2 28.3.3
*/

// Checks in this file:
//   CHK1: arrays of gates: xor, notif1 with a delay, pullup with a strength
//   CHK2: arrays of switches: rnmos, cmos with three delays, tranif0

module top;
  wire [1:0] o, p, a, b, en, nc, pc, io1, io2;
  // CHK1
  xor gx[1:0](o, a, b);
  notif1 #3 gn[1:0](o, a, en);
  pullup (strong1) gp[1:0](p);
  // CHK2
  rnmos sm[1:0](o, a, en);
  cmos #(1, 2, 3) sc[1:0](o, a, nc, pc);
  tranif0 st[1:0](io1, io2, en);
endmodule
