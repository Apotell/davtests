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
:name: gen_in_checker
:description: a conditional generate construct in a checker
:tags: 27.2
*/

package cfg;
  parameter bit STRICT = 1;
endpackage

checker chk (logic a, logic clk);
  if (cfg::STRICT) begin : s
    a1: assert property (@(posedge clk) a);
  end
  else begin : l
    c1: cover property (@(posedge clk) a);
  end
endchecker

module m (input logic clk, input logic a);
  chk u (a, clk);
endmodule
