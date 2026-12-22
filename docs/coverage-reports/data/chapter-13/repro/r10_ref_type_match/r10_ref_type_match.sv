module top;
  int i;
  logic [7:0] v;
  byte b;
  task automatic t(ref logic [7:0] a); endtask
  initial begin
    t(i);
    t(b);
    t(v);
  end
endmodule
