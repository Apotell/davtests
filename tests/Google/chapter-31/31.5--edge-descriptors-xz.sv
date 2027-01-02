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
// Edge-control specifiers whose descriptors start with x, X, z or Z (IEEE 1800-2023 31.5):
// "Edge transitions involving z are treated the same way as edge transitions involving x."

module tc31_edges_xz (input clk, input d, output q);
  specify
    $setup(d, edge [x0, x1] clk, 1);
    $setup(d, edge [z0, Z1, X0] clk, 1);
  endspecify
endmodule
