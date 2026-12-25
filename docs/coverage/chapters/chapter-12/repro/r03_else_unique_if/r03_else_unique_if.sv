module top;
  logic [1:0] a;
  logic b;
  always_comb begin
    unique if (a == 0) b = 0;
    else unique if (a == 1) b = 1;
  end
endmodule
