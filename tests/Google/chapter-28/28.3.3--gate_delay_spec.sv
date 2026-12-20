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
:name: gate_delay_spec
:description: propagation delays with zero to three values on gates and switches
:tags: 28.3.3 28.16
*/

// Checks in this file:
//   CHK1: LRM 28.16 Example 1: one, two and three delays
//   CHK2: no delay specification
//   CHK3: a single delay without parentheses
//   CHK4: delays on MOS, CMOS and bidirectional switches
//   CHK5: delays given by parameters

module top;
  parameter D1 = 2, D2 = 3, D3 = 4;
  wire out, in1, in2, in, ctrl, nc, pc, io1, io2;
  // CHK1
  and #(10) a1 (out, in1, in2);
  and #(10,12) a2 (out, in1, in2);
  bufif0 #(10,12,11) b3 (out, in, ctrl);
  // CHK2
  or o0(out, in1, in2);
  // CHK3
  not #5 n1(out, in1);
  // CHK4
  nmos #(1, 2, 3) m3(out, in, ctrl);
  cmos #(4, 5) c2(out, in, nc, pc);
  tranif1 #(6, 7) t2(io1, io2, ctrl);
  rtranif0 #8 t1(io1, io2, ctrl);
  // CHK5
  notif1 #(D1, D2, D3) p3(out, in, ctrl);
endmodule
