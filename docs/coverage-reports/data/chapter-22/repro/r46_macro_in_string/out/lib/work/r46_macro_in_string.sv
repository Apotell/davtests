
module m;
  initial begin
    $display("5");                  // 5 plain text after the backtick
    $display(":assert:(5 == 5)");   // 6 same text inside parentheses
    $display("%d", 5);              // 7 control: outside a string
  end
endmodule
