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
:name: gate_all_types
:description: one instance of each of the 26 built-in gates and switches of Table 28-1
:tags: 28.3.1
*/

// Checks in this file:
//   CHK1: the 14 logic gates of Table 28-1
//   CHK2: the 12 switches of Table 28-1

module top;
  wire o, a, b, en, nc, pc, io1, io2;
  // CHK1
  and g_and(o, a, b);
  nand g_nand(o, a, b);
  nor g_nor(o, a, b);
  or g_or(o, a, b);
  xnor g_xnor(o, a, b);
  xor g_xor(o, a, b);
  buf g_buf(o, a);
  not g_not(o, a);
  bufif0 g_bufif0(o, a, en);
  bufif1 g_bufif1(o, a, en);
  notif0 g_notif0(o, a, en);
  notif1 g_notif1(o, a, en);
  pulldown g_pulldown(o);
  pullup g_pullup(o);
  // CHK2
  cmos g_cmos(o, a, nc, pc);
  nmos g_nmos(o, a, en);
  pmos g_pmos(o, a, en);
  rcmos g_rcmos(o, a, nc, pc);
  rnmos g_rnmos(o, a, en);
  rpmos g_rpmos(o, a, en);
  tran g_tran(io1, io2);
  tranif0 g_tranif0(io1, io2, en);
  tranif1 g_tranif1(io1, io2, en);
  rtran g_rtran(io1, io2);
  rtranif0 g_rtranif0(io1, io2, en);
  rtranif1 g_rtranif1(io1, io2, en);
endmodule
