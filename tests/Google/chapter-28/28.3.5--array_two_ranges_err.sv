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
:name: array_two_ranges_err
:description: one instance identifier declared with two ranges, the illegal t_nand example of 28.3.5
:should_fail_because: one instance identifier shall be associated with only one range
:tags: 28.3.5
*/

module top;
  wire [7:0] o, a, b;
  nand #2 x_nand[0:3](o[3:0], a[3:0], b[3:0]), y_nand[4:7](o[7:4], a[7:4], b[7:4]);
  nand #2 t_nand[0:3](o[3:0], a[3:0], b[3:0]), t_nand[4:7](o[7:4], a[7:4], b[7:4]);  // ERR
endmodule
