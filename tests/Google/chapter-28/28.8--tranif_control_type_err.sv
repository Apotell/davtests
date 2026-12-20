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
:name: tranif_control_type_err
:description: tranif control inputs given by a real variable and by a net of a real user-defined net type
:should_fail_because: the control input of a tranif or rtranif device shall be a 4-state net, a 4-state variable or a 2-state variable
:tags: 28.8
*/

function automatic real rsum(input real drivers[]);
  rsum = 0.0;
  foreach (drivers[i]) rsum += drivers[i];
endfunction

nettype real rNet with rsum;

module top;
  wire a, b;
  real r;
  rNet rn;
  tranif1 t1(a, b, r);  // ERR1
  tranif0 t2(a, b, rn);  // ERR2
endmodule
