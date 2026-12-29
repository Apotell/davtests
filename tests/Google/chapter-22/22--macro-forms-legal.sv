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
:name: macro_forms_legal
:description: legal forms of text macros, conditional compilation and the line and file macros
:tags: 22.2 22.5.1 22.6 22.10 22.11.1 22.12 22.13
*/

`define N 4 // four bits
`define W /* block */ 8
`define \esc$mac 3
`define \M@CRO3 (a=5, b=0) (a + b)
`define F (2)
`define TWO_LINE(a) a + \
  1
`define ONE(a) a
`define OUTER `INNER
`define INNER 5
`define TOP(a,b) a + b
`define X 1
`define U `undef X

module top;
  logic [`N-1:0] a;
  logic [`W-1:0] b;
  logic N;
  localparam int E = `\esc$mac ;
  localparam int M3 = `\M@CRO3 (1);
  localparam int M3D = `\M@CRO3 ();
  localparam int P = `F;
  localparam int T = `TWO_LINE(2);
  localparam int C1 = $bits(`ONE({a,b}));
  localparam string S1 = `ONE("x,y");
  localparam int O = `OUTER;
  localparam int TT = `TOP(`TOP(3,1), `TOP(42,2));
`ifdef X
  wire w2;
`endif
`U
`ifdef X
  wire w_bad;
`else
  wire w3;
`endif
`ifdef UNDEFINED_A // `endif
  "`else" `define HID `endif
  wire w_bad2;
`else
  wire w1;
`endif
  localparam int L = `__LINE__;
  localparam string FN = `__FILE__;
`include "22--macro-forms-legal.svh"
  localparam int AFTER = `__LINE__;
  localparam string AFTER_FILE = `__FILE__;
endmodule

`pragma reset protect
`pragma resetall

module m2; endmodule `celldefine
module m3; endmodule
`endcelldefine

`celldefine module cellm; endmodule
`endcelldefine
