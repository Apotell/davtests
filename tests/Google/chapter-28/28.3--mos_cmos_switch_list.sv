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
:name: mos_cmos_switch_list
:description: lists of MOS and CMOS switch instances share one delay3; terminal order of each instance
:tags: 28.3 28.7 28.9
*/

// Checks in this file:
//   CHK1: nmos list with three delays, the first instance unnamed
//   CHK2: rpmos list with one min:typ:max delay
//   CHK3: cmos list with two delays, the second instance unnamed
//   CHK4: rcmos list without delay, control terminals swapped in rc2

module top;
  wire o1, o2, o3, o4, d1, d2, en, nc, pc;
  // CHK1
  nmos #(1, 2, 3) (o1, d1, en), n2(o2, d2, en);
  // CHK2
  rpmos #(4:5:6) p1(o3, d1, en), p2(o4, d2, en);
  // CHK3
  cmos #(2, 3) c1(o1, d1, nc, pc), (o2, d2, nc, pc);
  // CHK4
  rcmos rc1(o3, d1, nc, pc), rc2(o4, d2, pc, nc);
endmodule
