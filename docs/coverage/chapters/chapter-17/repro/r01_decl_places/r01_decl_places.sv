checker c_cu(logic a, logic clk);
  a1: assert property (@(posedge clk) a);
endchecker
package p;
  checker c_pkg(logic a, logic clk);
    a1: assert property (@(posedge clk) a);
  endchecker
endpackage
interface ifc(input logic clk);
  logic a;
  checker c_if(logic x); a1: assert property (@(posedge clk) x); endchecker
  c_if i_if(a);
endinterface
program prg(input logic clk);
  logic a;
  checker c_prg(logic x); a1: assert property (@(posedge clk) x); endchecker
  c_prg i_prg(a);
endprogram
module top(input logic clk);
  logic a, b;
  bit f, u;
  int ctr;
  checker c_outer(logic x, logic ck);
    checker c_inner(logic y, logic ck2); a1: assert property (@(posedge ck2) y); endchecker
    c_inner i_inner(x, ck);
  endchecker
  if (1) begin : g
    checker c_gen(logic x); a1: assert property (@(posedge clk) x); endchecker
    c_gen i_gen(a);
  end
  checker c_dir(logic d1, output bit o1, d2, input logic d3, d4 = 1'b1, logic ck, output int cnt = 0);
    always_ff @(posedge ck) cnt <= cnt + 1;
  endchecker
  c_cu i_cu(a, clk);
  c_outer i_outer(a, clk);
  c_dir i_dir(a, f, u, b, , clk, ctr);
endmodule
