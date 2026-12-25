extern interface c5_if(input logic clk, output logic q);
interface c5_if(.*);
  logic r;
endinterface
extern module m5(input logic clk, output logic q);
module m5(.*);
  logic r;
endmodule
module top;
  logic clk, q;
  c5_if u5(.clk(clk), .q(q));
  m5 v5(.clk(clk), .q(q));       // 12 control: the module form
endmodule
