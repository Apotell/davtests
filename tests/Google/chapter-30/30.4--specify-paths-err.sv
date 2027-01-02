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
:name: specify_paths_err
:description: module path declarations that break the rules of Clause 30
:should_fail_because: each module breaks one rule of 30.4.1, 30.4.3, 30.4.4.3, 30.4.4.4, 30.4.5, 30.5, 30.7.4.1 or 30.7.4.2
:tags: 30.4.1 30.4.3 30.4.4.3 30.4.4.4 30.4.5 30.5 30.7.4.1 30.7.4.2
*/

// ERR1-ERR3 (30.4.1): destination an input port, destination a local net, source an output port.
module e_terminals(input a, b, output q, r);
  wire w;
  assign w = a;
  specify
    (a => b) = 1;    // ERR1
    (a => w) = 1;    // ERR2
    (q => r) = 1;    // ERR3
  endspecify
endmodule

// ERR4 (30.4.4.4 Example 2): an ifnone path and an unconditional path for the same module path.
module e_ifnone(input a, b, output out);
  specify
    if (a) (b => out) = (2,2);
    if (b) (a => out) = (2,2);
    ifnone (a => out) = (1,1);
    (a => out) = (1,1);    // ERR4
  endspecify
endmodule

// ERR5 (30.4.5): parallel paths between terminals of different widths.
module e_width(input [3:0] v, input [1:0] n, input s, output [7:0] w, output [3:0] z, output t);
  specify
    (v => w) = 1;              // ERR5a
    (n => z) = 1;              // ERR5b
    (s => z) = 1;              // ERR5c
    (v => t) = 1;              // ERR5d
    (v[3:0] => z[1:0]) = 1;    // ERR5e
  endspecify
endmodule

// ERR6 (30.4.4.3 Example 4): the destination is a part-select, then a bit-select.
module e_reference(input clk, reset, data, output [3:0] q);
  specify
    if (reset)
      (posedge clk => (q[3:0]:data)) = (10,5);
    if (!reset)
      (posedge clk => (q[0]:data)) = (15,8);    // ERR6
  endspecify
endmodule

// ERR7 (30.4.4.3): the same edge and the same condition do not make the declarations unique.
module e_unique(input clk, reset, data, output [3:0] q);
  specify
    if (reset) (posedge clk => (q[0] : data)) = (10, 5);
    if (reset) (posedge clk => (q[0] : data)) = (15, 8);    // ERR7
  endspecify
endmodule

// ERR8 (30.4.3): the destination of a parallel edge-sensitive path is a part-select, or a whole vector.
module e_edge_part(input [3:0] clk, input data, output [3:0] q);
  specify
    (posedge clk => (q[3:0] : data)) = 1;    // ERR8a
  endspecify
endmodule

module e_edge_vector(input [3:0] clk, input data, output [3:0] q);
  specify
    (posedge clk => (q : data)) = 2;    // ERR8b
  endspecify
endmodule

// ERR9 (30.5): a delay value that is a variable or an input port.
module e_delay(input a, n, output q, q2);
  int v = 5;
  specify
    (a => q) = v;     // ERR9a
    (a => q2) = n;    // ERR9b
  endspecify
endmodule

// ERR10 (30.7.4.1) and ERR11 (30.7.4.2 Example 2): a pulse style or showcancelled declaration for an
// output that already appears in a module path declaration.
module e_pulse(input a, b, output out, out2);
  specify
    (a => out) = 1;
    pulsestyle_onevent out;    // ERR10
    (a => out2) = (2,3);
    (b => out2) = (3,4);
    showcancelled out2;        // ERR11
  endspecify
endmodule
