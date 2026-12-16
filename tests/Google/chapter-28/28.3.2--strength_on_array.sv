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
:name: strength_on_array
:description: a drive strength on arrays of gate instances and on a list mixing an array and a single gate
:tags: 28.3.2 28.3.5
*/

// Checks in this file:
//   CHK1: nand array with strength (weak0, pull1) and a delay
//   CHK2: bufif1 array with strength (highz0, strong1)
//   CHK3: an or array and a single or gate in one list share (pull0, pull1)

module top;
  wire [3:0] o, a, b;
  wire [1:0] q;
  wire r, en;
  // CHK1
  nand (weak0, pull1) #1 na[3:0](o, a, b);
  // CHK2
  bufif1 (highz0, strong1) ba[1:0](q, a[1:0], en);
  // CHK3
  or (pull0, pull1) oa[1:0](q, a[3:2], b[3:2]), os(r, a[0], b[0]);
endmodule
