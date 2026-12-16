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
:name: pull_terminal_selects
:description: pullup and pulldown sources on a bit-select, a part-select array, and tri and wand nets
:tags: 28.10 28.3.5
*/

// Checks in this file:
//   CHK1: pullup on a bit-select
//   CHK2: an array of pulldowns on a part-select, with a strength
//   CHK3: pull sources on a tri and a wand net

module top;
  wire [3:0] bus;
  tri t;
  wand wa;
  // CHK1
  pullup u0(bus[0]);
  // CHK2
  pulldown (strong0) da[3:1](bus[3:1]);
  // CHK3
  pullup (weak1) u1(t);
  pulldown d1(wa);
endmodule
