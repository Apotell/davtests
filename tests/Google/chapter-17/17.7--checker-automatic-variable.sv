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

// Illegal construct: a checker variable declared automatic (IEEE 1800-2023 Sec 17.7).

checker c(input logic clk);
  automatic logic v;
endchecker

module top;
endmodule

// Legal assignments to checker variables (Sec 17.7.1): a free variable on the left of a nonblocking
// assignment, and the sequence method triggered on the right.
checker c_assign(logic clk, logic a, logic b);
  rand bit fr;
  bit t;
  sequence s; @(posedge clk) a ##1 b; endsequence
  always_ff @(posedge clk) fr <= !fr;
  always_ff @(posedge clk) t <= s.triggered;
endchecker

// Design elements declared in a checker (Sec 17.2).
checker c_module(logic clk);
  module m_in; endmodule
endchecker
checker c_interface(logic clk);
  interface i_in; endinterface
endchecker
checker c_program(logic clk);
  program p_in; endprogram
endchecker
checker c_package(logic clk);
  package k_in; endpackage
endchecker
