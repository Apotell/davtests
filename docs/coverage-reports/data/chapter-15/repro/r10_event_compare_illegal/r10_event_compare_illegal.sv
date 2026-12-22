module top;
  event e1, e2;
  bit b;
  int i;
  initial begin
    b = (e1 < e2);
    i = e1 + 1;
    b = (e1 == e2);
  end
endmodule
