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

// The edge descriptor 00 (IEEE 1800-2023 31.5): edge_descriptor ::= 01 | 10 | z_or_x zero_or_one |
// zero_or_one z_or_x

module tc31_edge_00 (input clk, input clr, input d, output q);
  reg ntfr;
  specify
    $setup(d, edge [00] clk, 1);
  endspecify
endmodule
