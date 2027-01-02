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

// Legal uses of processes (IEEE 1800-2023 Sec 9.3.2, 9.4.2.4).

module fork_ref;
  task automatic t(ref int x);
    fork
      automatic int y = x;          // a by-reference argument in the initializer of a fork variable (9.3.2)
      begin
        $display(y);
      end
    join_none
  endtask
endmodule

module sequence_event;
  logic clk, a, w;
  sequence s(x);
    @(posedge clk) x ##1 a;
  endsequence
  initial @(s(w)) $display("ok");   // a sequence instance with a static argument (9.4.2.4)
endmodule

module legal_controls;
  logic a, b, d, clk;
  logic [1:0] e;
  process p;
  always_comb e[0] = b;             // each always_comb writes its own bit of e (9.2.2.2)
  always_comb e[1] = b;
  always_ff @(posedge clk iff d == 0 or posedge d)
    a <= d;                         // one event control, with iff and or (9.2.2.4)
  final $display("done");           // no timing control in final (9.2.3)
  initial p = process::self();      // a handle to the current process (9.7)
endmodule
