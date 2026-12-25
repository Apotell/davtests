module top;
  initial begin
    for (int i = 0; i < 4; i++) begin
      fork
        break;
      join
    end
    for (int i = 0; i < 4; i++) begin
      fork
        for (int j = 0; j < 2; j++) break;
      join
    end
  end
endmodule
