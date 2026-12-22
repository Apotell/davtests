module top;
  logic clk, a;
  function void f();
    expect (@(posedge clk) a);
  endfunction
endmodule
