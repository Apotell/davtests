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

// Illegal construct: two covergroups named cg in one module (IEEE 1800-2023 Sec 3.13).

module top(input logic clk, a);
  covergroup cg @(posedge clk);
    coverpoint a;
  endgroup
  covergroup cg @(posedge clk);
    coverpoint a;
  endgroup
endmodule

// Legal construct: bins of a real coverpoint with a tolerance (IEEE 1800-2023 Sec 19.5.1).
module tolerance(input logic clk);
  real r;
  covergroup cg_tolerance @(posedge clk);
    coverpoint r {
      bins absolute = {[8.5 +/- 0.1]};
      bins relative = {[9.0 +%- 5.0]};
    }
  endgroup
endmodule

// Legal construct: a cross named through a covergroup variable and through its covergroup
// (IEEE 1800-2023 Sec 19.6).
module cross_names(input logic clk);
  bit [3:0] a, b;
  covergroup covtype @(posedge clk);
    crs : cross a, b;
  endgroup
  covtype cov1 = new;
  initial cov1.crs.option.weight = 2;
  initial covtype::crs::type_option.weight = 2;
endmodule
