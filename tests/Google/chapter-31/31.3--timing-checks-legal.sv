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

// Legal system timing checks of 31.3 and 31.4 (IEEE 1800-2023), each with and without its optional
// arguments, including empty arguments, conditions and delayed signals (31.9.1, 31.9.2).

// 31.3: timing checks using a stability window.
module tc31_stability (input clk, input d, input rst, input en, input en2, output q);
  reg ntfr;
  wire d_clk, d_d, d_rst;
  specify
    $setup(d, posedge clk, 2);
    $setup(d, posedge clk, 2, ntfr);
    $setup(d, posedge clk, 2, );
    $hold(posedge clk, d, 1, ntfr);
    $setuphold(posedge clk, d, 2, 1);
    $setuphold(posedge clk, d, 2, 1, ntfr, en, en2, d_clk, d_d);
    $setuphold(posedge clk, d, 2, 1, ntfr, , en);
    $removal(posedge rst, clk, 3);
    $removal(posedge rst, clk, 3, ntfr);
    $recovery(posedge rst, clk, 3, ntfr);
    $recrem(posedge rst, clk, 3, 4);
    $recrem(posedge rst, clk, 3, 4, ntfr, , , d_rst, d_clk);
  endspecify
endmodule

// 31.4: timing checks for clock and control signals.
module tc31_clock (input clk, input d, output q);
  reg ntfr;
  specify
    $skew(posedge clk, d, 5);
    $skew(posedge clk, d, 5, ntfr);
    $timeskew(posedge clk, negedge d, 5);
    $timeskew(posedge clk, negedge d, 5, ntfr, 1, 0);
    $timeskew(posedge clk, negedge d, 5, , , 1);
    $fullskew(posedge clk, negedge d, 5, 6);
    $fullskew(posedge clk, negedge d, 5, 6, ntfr, 1, 1);
    $width(negedge clk, 10, 1);
    $width(negedge clk, 10, 0, ntfr);
    $period(posedge clk, 20);
    $period(posedge clk, 20, ntfr);
    $nochange(posedge clk, d, 0, 0);
    $nochange(negedge clk, d, 1, 2, ntfr);
  endspecify
