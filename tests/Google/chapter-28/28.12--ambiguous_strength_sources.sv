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
:name: ambiguous_strength_sources
:description: gate configurations of Figures 28-6, 28-9 and 28-16 that produce ambiguous strengths
:tags: 28.12 28.12.2
*/

// Checks in this file:
//   CHK1: Figure 28-16: two and gates with highz0 and weak0 strengths on one net
//   CHK2: Figures 28-6 and 28-9: bufif1 and bufif0 on one net, fed by pull1 and weak0 data

module fig28_16;
  logic a = 1, b, c = 0, d = 0;
  wire y;
  // CHK1
  and (strong1, highz0) N1(y, a, b);
  and (strong1, weak0) N2(y, c, d);
endmodule

module fig28_9;
  logic one = 1, zero = 0, ctl;
  wire pu1, we0, y;
  // CHK2
  buf (pull1, pull0) dpu(pu1, one);
  buf (weak1, weak0) dwe(we0, zero);
  bufif1 bt1(y, pu1, ctl);
  bufif0 bt0(y, we0, ctl);
endmodule
