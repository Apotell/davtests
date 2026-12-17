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

// IEEE 1800-2023 Sec 30.4.7.2/30.4.7.3: a polarity written against "=>" ("+=>", "-=>"). Sec 30.4.3
// (Syntax 30-4): an edge-sensitive path may be written without a data source.

// Checks in this file:
//   CHK1: (a +=> q) -- parallel path, positive polarity
//   CHK2: (b -=> q) -- parallel path, negative polarity
//   CHK3: (posedge clk => q) -- parallel edge-sensitive path without a data source
//   CHK4: (negedge clk *> q, r) -- full edge-sensitive path without a data source
//   CHK5: (posedge clk +=> (r : a)) -- edge-sensitive path with a data source, positive polarity
//   CHK6: if (en) (posedge clk -=> r) -- state-dependent edge-sensitive path without a data source

module top(input a, b, clk, en, output q, r);
  specify
    // CHK1
    (a +=> q) = 1;
    // CHK2
    (b -=> q) = 2;
    // CHK3
    (posedge clk => q) = 3;
    // CHK4
    (negedge clk *> q, r) = 4;
    // CHK5
    (posedge clk +=> (r : a)) = 5;
    // CHK6
    if (en) (posedge clk -=> r) = 6;
  endspecify
endmodule
