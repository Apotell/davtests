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
:name: process_forms_legal
:description: legal forms of Clause 9 procedures, blocks, statement labels and sequence events
:tags: 9.2.2.2 9.3.4 9.3.5 9.4.2.4 9.4.4
*/

// 9.2.2.2: independent elements of one variable written by two always_comb procedures.
module comb_elements;
  logic a, b;
  logic [1:0] e;
  always_comb e[0] = b;
  always_comb e[1] = a;
endmodule

// 9.3.4: an unnamed block that declares a variable is a scope of its own.
module unnamed_block_scope;
  initial begin
    int t;
    t = 1;
  end
endmodule

// 9.3.4: a variable of a named block in a static context is static.
module named_block_static;
  initial begin : nb
    int u;
    u = 2;
  end
endmodule

// 9.3.5: a label can be specified before any procedural statement.
module labeled_statements;
  logic a, b, clk;
  int q[4];
  initial begin
    l1: a = 1;
    l2: if (b) a = 0;
    l3: for (int k = 0; k < 4; k++) a = 1;
    l4: foreach (q[i]) q[i] = i;
    l5: while (a) a = 0;
    l6: repeat (2) @(posedge clk);
  end
endmodule

// 9.3.5: a statement with a label can be disabled.
module disable_labeled;
  logic a;
  initial begin
    l7: for (int k = 0; k < 4; k++) begin
      if (k == 2) disable l7;
    end
  end
endmodule

// 9.4.2.4 and 9.4.4: a sequence instance in an event control and in a wait on triggered.
module sequence_events;
  logic clk, a, b, w;
  sequence s0;
    @(posedge clk) a ##1 b;
  endsequence
  sequence s(x);
    @(posedge clk) x ##1 a;
  endsequence
  initial wait (s0.triggered) a = 1;
  initial @(s(w)) b = 1;
endmodule
