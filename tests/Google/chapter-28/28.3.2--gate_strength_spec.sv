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
:name: gate_strength_spec
:description: drive strength specifications on the gate types of Table 28-2
:tags: 28.3.2
*/

// Checks in this file:
//   CHK1: strength0 written first and strength1 written first
//   CHK2: LRM open-collector nor (highz1, strong0), and highz0
//   CHK3: strengths on buf/not and on the three-state gates
//   CHK4: no strength specification: strong0 and strong1
//   CHK5: strength followed by a delay

module top;
  wire o1, o2, o3, o4, o5, o6, o7, o8, o9, o10, o11;
  wire out1, in1, in2, a, b, en;
  // CHK1
  and (strong0, weak1) s01(o1, a, b);
  or (pull1, supply0) s10(o2, a, b);
  // CHK2
  nor (highz1, strong0) n1(out1, in1, in2);
  xor (highz0, pull1) hz0(o3, a, b);
  // CHK3
  buf (weak0, weak1) wb(o4, a);
  not (supply1, pull0) sn(o5, a);
  bufif0 (strong1, weak0) b0(o6, a, en);
  bufif1 (pull0, pull1) b1(o7, a, en);
  notif0 (supply0, supply1) n0(o8, a, en);
  notif1 (weak1, strong0) nf1(o9, a, en);
  // CHK4
  xnor dflt(o10, a, b);
  // CHK5
  nand (weak0, pull1) #(3, 4) sd(o11, a, b);
endmodule
