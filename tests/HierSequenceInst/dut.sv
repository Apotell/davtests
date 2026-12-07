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

// A hierarchical reference to a sequence is a sequence instance (IEEE 1800-2023 A.9.9, 16.8): a
// sequence declared in a clocking block (14.3), reached through a modport port (25.5.5), from the
// same module, and inside a sequence expression. The sequence a method is applied to is a sequence
// instance too (16.13.6), named plainly or hierarchically.

interface A_Bus(input logic clk);
  wire req, gnt;
  clocking sb @(posedge clk);
    input gnt;
    output req;
    sequence s1; req ##1 gnt; endsequence
  endclocking
  modport STB(clocking sb);
endinterface

program T(A_Bus.STB b2);
  cover property (b2.sb.s1);
endprogram

module local_ref(input logic clk);
  logic a, b;
  clocking cb @(posedge clk);
    sequence s2; a ##1 b; endsequence
  endclocking
  cover property (cb.s2);
  cover property (a ##1 cb.s2);
  sequence s3; a ##1 b; endsequence
  initial begin
    wait (s3.triggered);
    wait (cb.s2.triggered);
  end
endmodule

module top(input logic clk);
  A_Bus bus(clk);
  T t(bus);
  local_ref l(clk);
endmodule
