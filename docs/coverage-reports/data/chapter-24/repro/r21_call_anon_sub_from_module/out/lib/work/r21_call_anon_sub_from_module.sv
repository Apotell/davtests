program;
  task automatic pt();
  endtask
  function automatic int pf();
    return 1;
  endfunction
endprogram
program q;
  initial begin
    int a;
    pt();
    a = pf();
  end
endprogram
module top;
  int v;
  initial begin
    pt();
    v = pf();
  end
endmodule
