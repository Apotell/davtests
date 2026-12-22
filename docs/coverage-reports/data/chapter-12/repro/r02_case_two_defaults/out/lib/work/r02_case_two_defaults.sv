module top;
  logic [1:0] a;
  logic b;
  always_comb begin
    case (a)
      2'b00: b = 0;
      default: b = 1;
      default: b = 0;
    endcase
  end
endmodule
