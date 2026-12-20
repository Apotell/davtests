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
:name: tran_udnt
:description: tran and tranif switches connecting nets of one user-defined nettype
:tags: 28.8 6.6.7
*/

// Checks in this file:
//   CHK1: tran, tranif1 and tranif0 on two nets of the same user-defined nettype

function automatic real rsum(input real drivers[]);
  rsum = 0.0;
  foreach (drivers[i]) rsum += drivers[i];
endfunction

nettype real rNet with rsum;

module top;
  rNet a, b;
  wire en;
  // CHK1
  tran t1(a, b);
  tranif1 t2(a, b, en);
  tranif0 t3(a, b, en);
endmodule
