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
:name: array_range_single_index_err
:description: an array of nand instances declared with a single index g[4] instead of a range
:should_fail_because: the range of an array of gate instances is two constant expressions separated by a colon
:tags: 28.3.5
*/

module top;
  wire [3:0] o, a, b;
  nand g[4](o, a, b);  // ERR
endmodule
