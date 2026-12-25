checker c_ports(logic a, logic b, logic clk, output bit o);
  always_ff @(posedge clk) o <= a & b;
endchecker
checker c_dollar(int n, logic clk);
  a1: assert property (@(posedge clk) 1 ##[1:n] 1);
endchecker
module top(input logic clk);
  logic a, b;
  bit o1, o2, o3, o4;
  c_ports i_pos(a, b, clk, o1);
  c_ports i_named(.a(a), .b(b), .clk(clk), .o(o2));
  c_ports i_impl(.a, .b, .clk(clk), .o(o3));
  c_ports i_wild(.*, .o(o4));
  c_ports i_lit(a, b, clk, 1'b0);
  c_dollar i_dollar($, clk);
endmodule
module m_ctl(input logic a, b);
endmodule
module top_ctl;
  logic a, b;
  m_ctl u_impl(.a, .b);
  m_ctl u_wild(.*);
endmodule
