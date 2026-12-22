module DFF (output q, input d, input clk);
endmodule
module driver (in, out, en);
  input [3:0] in;
  output [3:0] out;
  input en;
  bufif0 ar[3:0] (out, in, en);
endmodule
module busdriver (busin, bushigh, buslow, enh, enl);
  input [15:0] busin;
  output [7:0] bushigh, buslow;
  input enh, enl;
  driver busar3 (busin[15:12], bushigh[7:4], enh);
  driver busar2 (busin[11:8], bushigh[3:0], enh);
  driver busar1 (busin[7:4], buslow[7:4], enl);
  driver busar0 (busin[3:0], buslow[3:0], enl);
endmodule
module busdriver_equiv (busin, bushigh, buslow, enh, enl);
  input [15:0] busin;
  output [7:0] bushigh, buslow;
  input enh, enl;
  driver busar[3:0] (.out({bushigh, buslow}), .in(busin),
                     .en({enh, enh, enl, enl}));
endmodule
module dffn (q, d, clk);
  parameter bits = 1;
  input [bits-1:0] d;
  output [bits-1:0] q;
  input clk;
  DFF dff[bits-1:0] (q, d, clk);
endmodule
module MxN_pipeline (in, out, clk);
  parameter M = 3, N = 4;
  input [M-1:0] in;
  output [M-1:0] out;
  input clk;
  wire [M*(N-1):1] t;
  dffn #(M) p[1:N] ({out, t}, {t, in}, clk);
endmodule
module top;
  wire [15:0] bi;
  wire [7:0] bh, bl;
  wire eh, el, clk;
  wire [2:0] i3, o3;
  busdriver bd (bi, bh, bl, eh, el);
  busdriver_equiv be (bi, bh, bl, eh, el);
  MxN_pipeline pl (i3, o3, clk);
endmodule
