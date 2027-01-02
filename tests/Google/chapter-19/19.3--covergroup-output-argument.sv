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

// Illegal construct: an output formal argument of a covergroup (IEEE 1800-2023 Sec 19.3).

module top;
  covergroup cg(output int x);
  endgroup
endmodule

// Legal construct: options that are assigned procedurally (IEEE 1800-2023 Sec 19.7, 19.7.1).
module procedural_options(input logic clk);
  bit [3:0] a_var;
  covergroup gc @(posedge clk);
    a : coverpoint a_var;
  endgroup
  gc g1 = new;
  initial g1.option.comment = "instance";
  initial g1.a.option.weight = 3;
  initial gc::type_option.comment = "type";
  initial gc::a::type_option.weight = 5;
endmodule
