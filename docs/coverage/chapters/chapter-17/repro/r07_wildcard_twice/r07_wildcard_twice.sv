checker c_ports(logic a, logic b, logic clk, output bit o);
  always_ff @(posedge clk) o <= a & b;
endchecker
module top(input logic clk);
  logic a, b;
  bit o;
  c_ports i_wild2(.*, .*, .o(o));
endmodule
