module top;
  function int f(); return 1; endfunction
  initial begin
    f();
    void'(f());
  end
endmodule
