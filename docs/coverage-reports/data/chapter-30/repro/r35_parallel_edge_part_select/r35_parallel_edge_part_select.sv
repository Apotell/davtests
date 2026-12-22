module top (input clk, data, output [7:0] q);
  specify
    (posedge clk => (q[0] : data)) = 1;            // 3 control: bit-select destination
    (posedge clk => (q[3:0] : data)) = 1;          // 4 illegal: a parallel edge-sensitive destination is a scalar or a bit-select
  endspecify
endmodule
