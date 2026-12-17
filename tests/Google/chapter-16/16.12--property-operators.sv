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

// IEEE 1800-2023 Sec 16.12.10-16.12.13 and 16.12.2: nexttime, always, eventually and their strong
// forms, and the strong()/weak() sequence properties.

module m(input logic clk, a, b);
  default clocking @(posedge clk); endclocking

  N1: assert property (nexttime a);
  N2: assert property (nexttime [1] a);
  N3: assert property (s_nexttime [2] a);
  A1: assert property (always [2:5] a);
  A2: assert property (always [1:$] a);
  A3: assert property (s_always [2:5] a);
  E1: assert property (eventually [1:3] a);
  E2: assert property (s_eventually [1:$] a);
  S1: cover property (strong(a ##1 b));
  W1: assert property (weak(a ##1 b));
endmodule
