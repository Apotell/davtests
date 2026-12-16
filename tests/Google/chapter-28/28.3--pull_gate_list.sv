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
:name: pull_gate_list
:description: lists of pullup and pulldown instances share one pull strength
:tags: 28.3 28.10
*/

// Checks in this file:
//   CHK1: pullup list with strength (pull0, strong1), second instance unnamed
//   CHK2: pullup list with strength (supply1, weak0)
//   CHK3: pulldown list with the single strength (strong0)
//   CHK4: pulldown list without strength, three instances

module top;
  wire p1, p2, p3, p4, p5, p6;
  // CHK1
  pullup (pull0, strong1) u1(p1), (p2);
  // CHK2
  pullup (supply1, weak0) u3(p3), u4(p4);
  // CHK3
  pulldown (strong0) d1(p5), d2(p6);
  // CHK4
  pulldown d3(p1), (p2), d5(p3);
endmodule
