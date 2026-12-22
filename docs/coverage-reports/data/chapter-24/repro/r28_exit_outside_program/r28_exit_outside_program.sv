module top;
  task automatic tm();
    $exit();
  endtask
  initial begin
    $exit();
    tm();
  end
  program p;
    initial begin
      $exit();
    end
    final $exit();
  endprogram
endmodule
