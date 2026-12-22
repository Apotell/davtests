interface pi #(int W = 8);
  logic [W-1:0] d;
endinterface
module top;
  pi #(16) p16();
  pi #(32) p32();
  virtual pi #(16) v16;
  virtual pi #(32) v32;
  initial begin
    v16 = p16;                   // 10 legal: same parameter values
    v16 = p32;                   // 11 illegal: parameter values do not match
    v16 = v32;                   // 12 illegal: parameter values do not match
  end
endmodule
