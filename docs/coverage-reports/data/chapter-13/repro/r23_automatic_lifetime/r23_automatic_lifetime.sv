module automatic ma;
  task t; endtask
  function int f(); return 0; endfunction
endmodule
module top;
  class C;
    task ct; endtask
  endclass
  task automatic at; int a; endtask
  function automatic int af(); int b; return b; endfunction
  task st; int c; endtask
  initial begin
    $display(at.a);
    $display(af.b);
    $display(st.c);
  end
endmodule
