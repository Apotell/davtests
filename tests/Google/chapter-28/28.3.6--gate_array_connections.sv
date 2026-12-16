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
:name: gate_array_connections
:description: terminal and port connections of arrays of gate and module instances (LRM Examples 2-4)
:tags: 28.3.6
*/

// Checks in this file:
//   CHK1: LRM Example 2, array of three-state buffers
//   CHK2: LRM Example 2, each buffer declared separately
//   CHK3: LRM Example 3, four driver instances on part-selects
//   CHK4: LRM Example 3, array of driver instances with concatenations
//   CHK5: LRM Example 4, a row of flip-flops and a pipeline of rows

module driver (in, out, en);
  input [3:0] in;
  output [3:0] out;
  input en;
  // CHK1
  bufif0 ar[3:0] (out, in, en);
endmodule

module driver_equiv (in, out, en);
  input [3:0] in;
  output [3:0] out;
  input en;
  // CHK2
  bufif0 ar3 (out[3], in[3], en);
  bufif0 ar2 (out[2], in[2], en);
  bufif0 ar1 (out[1], in[1], en);
  bufif0 ar0 (out[0], in[0], en);
endmodule

module busdriver (busin, bushigh, buslow, enh, enl);
  input [15:0] busin;
  output [7:0] bushigh, buslow;
  input enh, enl;
  // CHK3
  driver busar3 (busin[15:12], bushigh[7:4], enh);
  driver busar2 (busin[11:8], bushigh[3:0], enh);
  driver busar1 (busin[7:4], buslow[7:4], enl);
  driver busar0 (busin[3:0], buslow[3:0], enl);
endmodule

module busdriver_equiv (busin, bushigh, buslow, enh, enl);
  input [15:0] busin;
  output [7:0] bushigh, buslow;
  input enh, enl;
  // CHK4
  driver busar[3:0] (.out({bushigh, buslow}), .in(busin),
                     .en({enh, enh, enl, enl}));
endmodule

module DFF (q, d, clk);
  output q;
  input d, clk;
endmodule

module dffn (q, d, clk);
  parameter bits = 1;
  input [bits-1:0] d;
  output [bits-1:0] q;
  input clk;
  // CHK5
  DFF dff[bits-1:0] (q, d, clk);
endmodule

module MxN_pipeline (in, out, clk);
  parameter M = 3, N = 4;
  input [M-1:0] in;
  output [M-1:0] out;
  input clk;
  wire [M*(N-1):1] t;
  // CHK5
  dffn #(M) p[1:N] ({out, t}, {t, in}, clk);
endmodule
