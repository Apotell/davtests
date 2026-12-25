package p;
  covergroup cg_p(ref int v);
    coverpoint v;
  endgroup
endpackage
interface i_if(input logic clk);
  logic [3:0] a;
  covergroup cg_i @(posedge clk);
    coverpoint a;
  endgroup
  cg_i ci = new;
endinterface
program prg(input logic clk);
  logic [3:0] a;
  covergroup cg_g @(posedge clk);
    coverpoint a;
  endgroup
  cg_g cg = new;
endprogram
checker chk(logic clk, logic [3:0] a);
  covergroup cg_c @(posedge clk);
    coverpoint a;
  endgroup
  cg_c cc = new();
endchecker
class C;
  bit [3:0] a;
  covergroup cg_k;
    coverpoint a;
  endgroup
  function new();
    cg_k = new;
  endfunction
endclass
module top(input logic clk);
  int v;
  logic [3:0] a;
  covergroup cg_m @(posedge clk);
    coverpoint a;
  endgroup
  cg_m cm = new;
  p::cg_p cp = new(v);
  C k = new;
  i_if ii(clk);
  prg pg(clk);
  chk ck(clk, a);
endmodule
