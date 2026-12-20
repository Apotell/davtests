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
:name: gate_array_dup_name_err
:description: one instance identifier used with two ranges
:should_fail_because: one instance identifier shall be associated with only one range to declare an array of instances
:tags: 28.3.5
*/

module top;
  wire [3:0] o1, o2, a, b;
  nand #2 t_nand[0:3](o1, a, b), t_nand[4:7](o2, a, b);  // ERR
endmodule
