module top;
  logic a;
  initial begin
    automatic logic ck = 0;
    a1: assert property (@(posedge ck) a);
  end
endmodule
