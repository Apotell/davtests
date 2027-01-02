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

// A timing check in procedural code (IEEE 1800-2023 31.2): "no timing check can appear in procedural
// code".

module tc31_initial (input clk, input clr, input d, output q);
  reg ntfr;
  initial $hold(clk, d, 1);
endmodule
