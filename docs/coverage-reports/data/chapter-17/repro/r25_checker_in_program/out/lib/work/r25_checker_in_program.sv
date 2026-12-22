program prg(input logic clk);
  logic a;
  checker c_prg(logic x); a1: assert property (@(posedge clk) x); endchecker
  c_prg i_prg(a);
endprogram
interface ifc(input logic clk);
  logic a;
  checker c_if(logic x); a1: assert property (@(posedge clk) x); endchecker
  c_if i_if(a);
endinterface
