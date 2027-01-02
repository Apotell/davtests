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

// A min:typ:max limit without parentheses (IEEE 1800-2023 A.7.5.2): timing_check_limit ::= expression,
// and a mintypmax_expression is an expression only inside parentheses (A.8.4).

module tc31_bare_mtm (input clk, input clr, input d, output q);
  reg ntfr;
  specify
    $setup(d, posedge clk, 1:2:3);
  endspecify
endmodule
