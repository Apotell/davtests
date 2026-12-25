module top;
  int y;
  program p;
    int x;
    initial x = 1;
  endprogram
  program q;
    int z;
    initial begin
      p.x = 2;
      z = top.y;
    end
  endprogram
  wire w;
  initial begin
    y = p.x;
    p.x = 3;
  end
  assign w = p.x;
endmodule
