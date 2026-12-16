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
:name: tri_pull_equivalents
:description: tri0 and tri1 nets beside wires with pulldown/pullup sources and pull-strength assignments
:tags: 28.15.1 6.6.5 28.10
*/

// Checks in this file:
//   CHK1: the tri0 and tri1 nets
//   CHK2: wires with pulldown and pullup sources
//   CHK3: wires with continuous pull-strength assignments

module top;
  // CHK1
  tri0 t0;
  tri1 t1;
  // CHK2
  wire w0, w1;
  pulldown pd(w0);
  pullup pu(w1);
  // CHK3
  wire a0, a1;
  assign (highz1, pull0) a0 = 1'b0;
  assign (pull1, highz0) a1 = 1'b1;
endmodule
