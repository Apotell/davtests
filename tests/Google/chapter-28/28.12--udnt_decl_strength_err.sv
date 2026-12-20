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
:name: udnt_decl_strength_err
:description: a net of a user-defined nettype declared with a drive strength
:should_fail_because: nets with user-defined nettypes shall not have strength levels
:tags: 28.12 6.7
*/

function automatic real rsum(input real drivers[]);
  rsum = 0.0;
  foreach (drivers[i]) rsum += drivers[i];
endfunction
nettype real rNet with rsum;

module top;
  rNet (strong0, strong1) n;  // ERR
endmodule
