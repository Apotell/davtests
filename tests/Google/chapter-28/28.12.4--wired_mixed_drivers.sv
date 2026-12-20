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
:name: wired_mixed_drivers
:description: wired nets driven with the same strength by a gate and a continuous assignment
:tags: 28.12.4 6.6.3
*/

// Checks in this file:
//   CHK1: a gate and a continuous assignment of the same strength on each wired net type
//   CHK2: a vector wand net with two weak drivers

module top;
  logic one = 1'b1;
  wand wa;
  triand ta;
  wor wo;
  trior to;
  // CHK1
  buf (pull0, pull1) ga(wa, one), gt(ta, one), go(wo, one), gr(to, one);
  assign (pull0, pull1) wa = 1'b0;
  assign (pull0, pull1) ta = 1'b0;
  assign (pull0, pull1) wo = 1'b0;
  assign (pull0, pull1) to = 1'b0;
  // CHK2
  wand [3:0] wv;
  assign (weak0, weak1) wv = 4'b1100;
  assign (weak0, weak1) wv = 4'b1010;
endmodule
