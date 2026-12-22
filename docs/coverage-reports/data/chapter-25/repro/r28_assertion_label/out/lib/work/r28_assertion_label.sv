interface bus_if (input logic clk);
  logic req, gnt;
  property p_req_gnt;
    @(posedge clk) req |-> ##[1:3] gnt;
  endproperty
  a_req_gnt : assert property (p_req_gnt);   // 6 labelled concurrent assertion
endinterface
module top;
  logic clk;
  bus_if b(clk);
endmodule
