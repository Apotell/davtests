`define NUM 5
module m;
  initial begin
    $display("`NUM");                  // 5 plain text after the backtick
    $display(":assert:(`NUM == 5)");   // 6 same text inside parentheses
    $display("%d", `NUM);              // 7 control: outside a string
  end
endmodule
