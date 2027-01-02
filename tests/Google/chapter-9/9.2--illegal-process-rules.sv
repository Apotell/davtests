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

// Rules on processes (IEEE 1800-2023 Clause 9). Each line marked illegal breaks one of them.

module writers;
  logic a, b, c, d, en, clk;
  logic [1:0] e;
  always_comb a = b;
  initial a = 1;                    // illegal: a is written by always_comb (9.2.2.2)
  always_latch if (en) c <= b;
  always @(b) c = b;                // illegal: c is written by always_latch (9.2.2.3)
  always_ff @(posedge clk) d <= b;
  initial d = 0;                    // illegal: d is written by always_ff (9.2.2.4)
  always_comb e[0] = b;             // legal: each always_comb writes its own bit of e
  always_comb e[1] = b;
endmodule

module ff_timing;
  logic a, b, d, clk;
  always_ff @(posedge clk) begin
    @(negedge clk) a <= 0;          // illegal: a second event control (9.2.2.4)
  end
  always_ff @(posedge clk)
    #1 b <= d;                      // illegal: a blocking timing control (9.2.2.4)
endmodule

module final_timing;
  logic a, b;
  final begin
    @(b) $display("b changed");     // illegal: an event control in final (9.2.3)
  end
  final #5 a = 1;                   // illegal: a delay in final (9.2.3)
endmodule

module sequence_args;
  logic clk, a;
  sequence s(x);
    @(posedge clk) x ##1 a;
  endsequence
  task automatic t;
    logic v;
    @(s(v));                        // illegal: v is an automatic variable (9.4.2.4)
  endtask
endmodule

class myproc extends process;       // illegal: process cannot be extended (9.7)
endclass

module process_new;
  process p;
  initial begin
    p = new;                        // illegal: an object of class process cannot be created (9.7)
    p = process::self();            // legal
  end
endmodule

module ff_function_writer;
  logic clk, f, g;
  function void set_f(logic v);
    f = v;
  endfunction
  always_ff @(posedge clk) set_f(g);
  initial f = 0;                    // illegal: f is written by always_ff through set_f (9.2.2.4)
endmodule

module fork_nested_return;
  task t;
    fork
      begin
        return;                     // illegal: a return inside a fork-join block (9.3.2)
      end
    join
  endtask
endmodule

module event_not_singular;
  int arr[4];
  initial @(arr) $display("x");     // illegal: an event expression shall be singular (9.4.2)
endmodule

module disable_function;
  function void f2;
    disable f2;                     // illegal: a function cannot be disabled (9.6.2)
  endfunction
endmodule
