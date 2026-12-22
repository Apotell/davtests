module top;
  int a;
  initial begin
    $display("%d", a);        // legal (control)
    $display("%m %l %%");     // legal: %m, %l and %% take no argument (control)
    $display("%k", a);        // illegal: undefined format specifier
    $display("%d");           // illegal: no argument for %d
    $display("%d %d", a);     // illegal: no argument for the second %d
  end
endmodule
