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
:name: zero_delays_and_net_kinds
:description: explicit zero gate, net and assignment delays, and net delays on wand, wor, tri0, tri1 and uwire nets
:tags: 28.16 6.6 10.3.3
*/

// Checks in this file:
//   CHK1: explicit zero gate delays and a gate with no delay
//   CHK2: an explicit zero net delay and a net with no delay
//   CHK3: an explicit zero assignment delay and an assignment with no delay
//   CHK4: net delays on wand, wor, tri0, tri1 and uwire nets

module top;
  wire o1, o2, o3, a, b, en;
  // CHK1
  and #0 g1(o1, a, b);
  bufif1 #(0, 0, 0) g2(o2, a, en);
  and g3(o3, a, b);
  // CHK2
  wire #0 z1;
  wire z2;
  // CHK3
  wire w1, w2;
  assign #0 w1 = a;
  assign w2 = a;
  // CHK4
  wand #4 nw;
  wor #(1, 2) nr;
  tri0 #(3, 4, 5) n0;
  tri1 #(6:7:8) n1;
  uwire #(2, 1) nu;
endmodule
