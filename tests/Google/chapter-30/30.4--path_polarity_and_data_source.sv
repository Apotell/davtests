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

// IEEE 1800-2023 Sec 30.4.7.2/30.4.7.3: a polarity written against "=>" ("+=>", "-=>"). Sec 30.4.3
// (Syntax 30-4): an edge-sensitive path may be written without a data source.

// Checks in this file:
//   CHK1: (a +=> q) -- parallel path, positive polarity
//   CHK2: (b -=> q) -- parallel path, negative polarity
//   CHK3: (posedge clk => q) -- parallel edge-sensitive path without a data source
//   CHK4: (negedge clk *> q, r) -- full edge-sensitive path without a data source
//   CHK5: (posedge clk +=> (r : a)) -- edge-sensitive path with a data source, positive polarity
//   CHK6: if (en) (posedge clk -=> r) -- state-dependent edge-sensitive path without a data source

module top(input a, b, clk, en, output q, r);
  specify
    // CHK1
    (a +=> q) = 1;
    // CHK2
    (b -=> q) = 2;
    // CHK3
    (posedge clk => q) = 3;
    // CHK4
    (negedge clk *> q, r) = 4;
    // CHK5
    (posedge clk +=> (r : a)) = 5;
    // CHK6
    if (en) (posedge clk -=> r) = 6;
  endspecify
endmodule

// Legal module path declarations (30.3, 30.4.2-30.4.7): simple, edge-sensitive, state-dependent
// and ifnone paths.

// Simple paths, full and parallel connections, multiple paths, polarity, and an empty second block.
module m_simple(input a, b, c, d, s, input [3:0] v, output q, output [3:0] w, output [7:0] o, output q1, q2);
  specify
    (a => q) = 10;
    (b => q) = (12);
    (c, d *> q) = 18;
    (v => w) = (3, 4);
    (s *> o) = 1;
    (v *> o) = 2;
    (a, v *> q1, w) = 10;
    (v[1:0] *> w[3], w[2:1]) = 5;
    (a => w[0]) = 1;
    (a + *> q2) = 1;
    (b - *> q2) = 2;
  endspecify
  specify
  endspecify
endmodule

// Edge-sensitive paths.
module m_edge(input clock, input [1:0] clk2, input in, d, output out, q1, q2, q3);
  specify
    (posedge clock => (out +: in)) = (10, 8);
    (negedge clk2[0] => (q1 -: in)) = (10, 8);
    (clock => (q2 : in)) = (10, 8);
    (edge clock => (q3 : d)) = 1;
    (posedge clock *> (q1, q2 : d)) = 2;
  endspecify
endmodule

// Simple state-dependent paths (30.4.4.2 Example 2) and the operands and operators of a condition.
module m_cond(input a, b, input [3:0] v, input [7:0] i1, i2, input [2:1] opcode, output q, output [7:0] o1);
  wire n;
  specify
    if (opcode == 2'b00) (i1, i2 *> o1) = (25.0, 25.0);
    if (opcode == 2'b01) (i1 => o1) = (5.6, 8.0);
    (opcode *> o1) = (6.1, 6.5);
    if (v == 4'b0101) (a => q) = 1;
    if (1'b1) (a => q) = 2;
    if (n) (b => q) = 3;
    if (~a) (b => q) = 4;
    if (a & b | a ^ b) (a => q) = 5;
    if (a ^~ b || a ~^ b) (a => q) = 6;
    if (a != b && !b) (a => q) = 7;
    if (&v | ~&v | ~|v | ^v) (b => q) = 8;
    if (a ? b : n) (a => q) = 9;
  endspecify
endmodule

// Edge-sensitive state-dependent paths (30.4.4.3 Examples 1 to 3).
module m_sdedge(input clock, clk, reset, clear, cntrl, data, in, output out, output [3:0] q);
  specify
    if ( !reset && !clear )
      ( posedge clock => ( out +: in ) ) = (10, 8) ;
    ( posedge clk => ( q[0] : data ) ) = (10, 5);
    ( negedge clk => ( q[0] : data ) ) = (20, 12);
    if (reset)
      (posedge clk => ( q[1] : data ) ) = (15, 8);
    if (!reset && cntrl)
      (posedge clk => ( q[1] : data ) ) = (6, 2);
  endspecify
endmodule

// The ifnone condition (30.4.4.4 Example 1, and an ifnone path with no state-dependent path).
module m_ifnone(input IN, C1, CLK, D, a, output OUT, Q, q2);
  specify
    if (C1) (IN => OUT) = (1,1);
    ifnone (IN => OUT) = (2,2);
    if (C1) (posedge CLK => (Q +: D)) = (1,1);
    ifnone (CLK => Q) = (2,2);
    ifnone (a => q2) = 3;
  endspecify
endmodule
