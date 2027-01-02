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
/*
:name: assertion_static_info
:description: Assertion handles and static assertion information read through VPI
:tags: 39.3.1 39.3.2
*/

module top(input logic clk, input logic a, input logic b);
  default clocking cb @(posedge clk); endclocking
  a1: assert property (@(posedge clk) a |-> b);
  m1: assume property (@(posedge clk) a);
  c1: cover property (@(posedge clk) a ##1 b);
  r1: restrict property (@(posedge clk) b);
  a2: assert property (a |=> b);
  assert property (@(posedge clk) b);
  initial begin
    ia1: assert (a);
    im1: assume (b);
    ic1: cover (a && b);
  end
endmodule

// Instances of declared properties and sequences. clocked and steps have a clock of their own.
module declared(input logic clk, input logic clk2, input logic a, input logic b);
  default clocking cb @(posedge clk); endclocking
  property clocked;
    @(negedge clk2) a |-> b;
  endproperty
  property plain;
    a |-> b;
  endproperty
  sequence steps;
    @(negedge clk2) a ##1 b;
  endsequence
  p1: assert property (clocked);
  p2: assert property (plain);
  s1: cover property (steps);
  u1: assert #0 (a || b);
  always @(posedge clk) begin : named
    n1: assert property (a |-> b);
  end
endmodule
