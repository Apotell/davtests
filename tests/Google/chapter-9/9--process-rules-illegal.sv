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
:name: process_rules_illegal
:description: Clause 9 rules on procedures, blocks, sequence events and the process class
:should_fail_because: each module breaks one rule of Clause 9
:tags: 9.2.2.2 9.2.2.3 9.2.2.4 9.2.3 9.3.2 9.3.4 9.3.5 9.4.2.4 9.7
*/

module comb_other_process;
  logic a, b;
  always_comb a = b;
  initial a = 1;
endmodule

module comb_overlapping_elements;
  logic a, b;
  logic [1:0] e;
  always_comb e[0] = b;
  always_comb e[0] = a;
endmodule

module latch_other_process;
  logic en, b, c;
  always_latch if (en) c <= b;
  always @(b) c = b;
endmodule

module ff_other_process;
  logic clk, b, d;
  always_ff @(posedge clk) d <= b;
  initial d = 0;
endmodule

module ff_function_other_process;
  logic clk, b, f;
  function void setf(input logic v);
    f = v;
  endfunction
  always_ff @(posedge clk) setf(b);
  initial f = 0;
endmodule

module ff_timing_controls;
  logic clk, d, g, h;
  always_ff @(posedge clk) begin
    g <= 0;
    @(negedge clk) g <= 1;
  end
  always_ff @(posedge clk) begin
    #1 h <= d;
  end
endmodule

module final_timing_controls;
  logic b, en;
  final begin
    @(b) $display("b");
  end
  final #5 en = 1;
endmodule

module fork_return;
  task t1;
    fork
      #20;
      return;
    join_none
  endtask
endmodule

module block_end_names;
  initial fork : fk1
  join : fk2
  initial lb1 : begin
  end : lb2
endmodule

module sequence_automatic_argument;
  logic clk, a;
  sequence s(x);
    @(posedge clk) x ##1 a;
  endsequence
  task automatic t2;
    logic v;
    @(s(v));
  endtask
endmodule

class myproc extends process;
endclass

module process_new;
  process p;
  initial p = new;
endmodule
