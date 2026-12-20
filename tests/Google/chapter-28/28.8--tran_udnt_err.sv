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
:name: tran_udnt_err
:description: bidirectional switches connecting different net types
:should_fail_because: a bidirectional switch may not connect two different user-defined net types, or a user-defined and a built-in net type; rtran devices connect only to scalar built-in nets
:tags: 28.8 6.6.7
*/

function automatic real rsum(input real drivers[]);
  rsum = 0.0;
  foreach (drivers[i]) rsum += drivers[i];
endfunction

nettype real rNet with rsum;
nettype real sNet with rsum;

module top;
  rNet a, a2;
  sNet c;
  wire w, en;
  tran t1(a, c);  // ERR1
  tranif0 t2(a, w, en);  // ERR2
  rtran t3(a, a2);  // ERR3
endmodule
