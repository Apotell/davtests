module top;
  int x;
  initial begin
    for (int i = 0, j = i + 1; i < 4; i++, j++) ;
    for (x = 0, int y = 0; x < 4; x++) ;
  end
endmodule
