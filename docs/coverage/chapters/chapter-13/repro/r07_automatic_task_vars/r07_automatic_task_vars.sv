module top;
  logic g;
  task automatic t();
    logic a;
    a <= 1;
    assign g = a;
    force g = a;
    g <= @(a) 1;
    $monitor(a);
    assign a = 1;
    a = 1;
  endtask
endmodule
