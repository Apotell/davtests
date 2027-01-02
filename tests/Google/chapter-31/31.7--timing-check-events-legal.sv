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
// Legal timing check events and limits (IEEE 1800-2023): conditioned events (31.7), a vector signal
// (31.8), limits that are min:typ:max expressions or use specparams (31.2) and edge-control
// specifiers made of digits (31.5).

module tc31_conditions (input clk, input d, input en, input [3:0] bus, input [7:0] dat, output q);
  specparam tMod = 4;
  specify
    specparam tSpec = 2;
    $setup(d, posedge clk &&& en, 1);
    $setup(d, posedge clk &&& ~en, 1);
    $setup(d, posedge clk &&& (en === 0), 1);
    $setup(d, posedge clk &&& en == 1'b1, 1);
    $hold(posedge clk, d &&& en != 'B0, 1);
    $hold(posedge clk, d &&& en !== 1'B1, 1);
    $setup(d, posedge clk &&& bus, 1);
    $setup(dat, posedge clk, 10);
    $setup(d, posedge clk, (1:2:3));
    $setup(d, posedge clk, tSpec);
    $hold(posedge clk, d, tMod);
    $width(posedge clk, tSpec + tMod, 0);
  endspecify
endmodule

module tc31_edges (input clk, input d, output q);
  specify
    $setup(d, edge [01] clk, 1);
    $setup(d, edge [01, 10] clk, 1);
    $setup(d, edge [0x, 1x] clk, 1);
    $setup(d, edge [0z, 1z] clk, 1);
  endspecify
endmodule
