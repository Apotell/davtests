module sub; endmodule
interface ifc; endinterface
program prg; endprogram
checker c(logic clk);
  sub u1();
  ifc u2();
  prg u3();
endchecker
module top(input logic clk);
  c i1(clk);
endmodule
