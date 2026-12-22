class par_cls #(int a = 25);
  parameter int b = 23;
endclass
module top;
  initial begin
    $display(par_cls::b);
    $display(par_cls#()::b);
  end
endmodule
// line 6: illegal, unadorned parameterized class name as a :: prefix outside the class (8.25.1)
// line 7: control, legal: explicit default specialization
