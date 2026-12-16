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
:name: udnt_assign_strength
:description: continuous assignments with drive strengths on nets of a user-defined nettype and of its alias
:tags: 28.12 6.6.7 10.3.4
*/

function automatic real rsum(input real drivers[]);
  rsum = 0.0;
  foreach (drivers[i]) rsum += drivers[i];
endfunction
nettype real rNet with rsum;
nettype rNet aNet;

// Checks in this file:
//   CHK1: two drivers with strengths on a net of the nettype rNet
//   CHK2: two drivers, one with a strength, on a net of the alias nettype aNet
//   CHK3: a built-in wire driven with a strength

module top;
  real r1, r2;
  rNet n;
  aNet an;
  wire w;
  // CHK1
  assign (strong0, weak1) n = r1;
  assign (pull0, pull1) n = r2;
  // CHK2
  assign (weak0, weak1) an = r1;
  assign an = r2;
  // CHK3
  assign (weak0, supply1) w = 1'b1;
endmodule
