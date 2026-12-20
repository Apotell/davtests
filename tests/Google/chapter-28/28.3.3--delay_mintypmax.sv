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
:name: delay_mintypmax
:description: min:typ:max delay values in one, two and three delay positions of gates and switches
:tags: 28.3.3 28.16
*/

// Checks in this file:
//   CHK1: one min:typ:max value (n-input gate)
//   CHK2: two min:typ:max values (n-output gate)
//   CHK3: three min:typ:max values (three-state gate and MOS switch)
//   CHK4: plain and min:typ:max values mixed, a parameter inside one

module top;
  parameter D = 2;
  wire o, a, b, en, nc, pc, io1, io2;
  // CHK1
  and #(1:2:3) g1(o, a, b);
  // CHK2
  buf #(1:2:3, 4:5:6) g2(o, a);
  // CHK3
  bufif1 #(1:2:3, 4:5:6, 7:8:9) g3(o, a, en);
  rnmos #(1:1:1, 2:2:2, 3:3:3) g4(o, a, en);
  // CHK4
  tranif0 #(5, 1:2:3) g5(io1, io2, en);
  cmos #(1, D:3:4, 5) g6(o, a, nc, pc);
endmodule
