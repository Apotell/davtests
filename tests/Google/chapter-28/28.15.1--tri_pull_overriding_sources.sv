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
:name: tri_pull_overriding_sources
:description: three-state gates, a switch and a part-select assignment driving tri0 and tri1 nets
:tags: 28.15.1 28.6 28.7 6.6.5
*/

// Checks in this file:
//   CHK1: a three-state gate driving a tri0 net
//   CHK2: a three-state gate and a switch driving a tri1 net
//   CHK3: an assignment to part of a tri0 vector

module top;
  logic d = 1'b1, en = 1'b0;
  tri0 t0;
  tri1 t1;
  tri0 [3:0] tv;
  // CHK1
  bufif1 g0(t0, d, en);
  // CHK2
  notif0 g1(t1, d, en);
  nmos s1(t1, d, en);
  // CHK3
  assign tv[1:0] = {d, d};
endmodule
