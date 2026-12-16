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
:name: trireg_charge_storage
:description: trireg nets of each charge strength charged by drivers that turn off
:tags: 28.15.2 6.6.4 28.6 28.8
*/

// Checks in this file:
//   CHK1: a small trireg charged by a three-state gate
//   CHK2: a large trireg charged through a bidirectional switch
//   CHK3: a medium (default) trireg charged by an assignment
//   CHK4: stimulus turning the drivers off

module top;
  logic d = 1'b1, en = 1'b1;
  wire src;
  // CHK1
  trireg (small) cs;
  bufif1 g(cs, d, en);
  // CHK2
  trireg (large) cl;
  tranif1 t(cl, src, en);
  assign src = d;
  // CHK3
  trireg cm;
  assign cm = en ? d : 1'bz;
  // CHK4
  initial #10 en = 1'b0;
endmodule
