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

// Uses of the compilation-unit items declared in unit_items.sv. "C #(8) h;" is a variable of a
// parameterized class type, not a net with a delay (A.2.1.3: a net_declaration starting with a name
// requires a net type declared with nettype).

module top(input logic clk, input logic a);
  C #(8) h;
  ck c1 (a);
  assert property (@(posedge clk) pr(a));
  assert property (@(posedge clk) sq(a));
endmodule
