module top;
  function int f(); return 1; endfunction
  function void v(); endfunction
  int x;
  initial begin
    v;
    x = f;
  end
endmodule
