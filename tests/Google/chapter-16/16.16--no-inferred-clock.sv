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

// IEEE 1800-2023 Sec 16.16: a concurrent assertion shall have a clock.
module m_unclocked(input logic clk, a, b);
  A_PLAIN: assert property (a |-> b);
  C_PLAIN: cover property (a ##1 b);
  initial begin
    A_INIT: assert property (a);
  end
endmodule

module m_clocked(input logic clk, a, b);
  property p_clk; @(posedge clk) a |-> b; endproperty
  A_EXPL: assert property (@(posedge clk) a |-> b);
  A_NAMED: assert property (p_clk);
  always @(posedge clk) begin
    A_PROC: assert property (a |-> b);
  end
endmodule

module m_default(input logic clk, a, b);
  default clocking cb @(posedge clk); endclocking
  A_DEF: assert property (a |-> b);
endmodule

module m_named_unclocked(input logic a, b);
  property p_noclk; a |-> b; endproperty
  A_PROP: assert property (p_noclk);
endmodule

// Where the clock of an assertion with a default clocking comes from (Sec 16.16 a, c, d; 16.14.6).
module m_resolution(input logic clk, clk2, a, b, rst);
  logic q1, q2;
  clocking cb @(posedge clk);
  endclocking
  default clocking cb;
  property p_own; @(posedge clk2) a |-> b; endproperty

  A_OWN_DEF: assert property (p_own);
  A_CB_EVENT: assert property (@(cb) a |-> b);
  always @(posedge clk2) begin
    #1 q1 <= a;
    A_DELAY: assert property (a |-> b);
  end
  always @(posedge clk2 or posedge rst) begin
    if (rst) q2 <= 1'b0;
    A_OR: assert property (a |-> b);
  end
  C_SEQ: cover sequence (@(posedge clk) disable iff (rst) a ##1 b);
endmodule

// Without a default clocking, the leading clock of the instantiated declaration (Sec 16.16 b, f).
module m_instances(input logic clk, clk2, a, b);
  clocking cb2 @(posedge clk2);
    property p_cb2; a ##1 b; endproperty
  endclocking
  property p_neg; @(negedge clk) a |-> b; endproperty
  sequence s_pos; @(posedge clk) a ##1 b; endsequence
  property p_not; not s_pos; endproperty

  B_OWN: assert property (p_neg);
  B_MEMBER: assert property (cb2.p_cb2);
  B_SEQ: assert property (p_not);
endmodule
