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
:name: array_range_nonconst_err
:description: an array of nand instances whose range bound is a variable
:should_fail_because: the range of an array of instances is specified by two constant expressions
:tags: 28.3.5
*/

module top;
  wire [3:0] o, a, b;
  logic [1:0] n;
  nand g[n:0](o, a, b);  // ERR
endmodule
