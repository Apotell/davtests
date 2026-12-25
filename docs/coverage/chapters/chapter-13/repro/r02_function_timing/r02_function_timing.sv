module top;
  logic clk, e;
  function void f1(); #1 e = 0; endfunction
  function void f2(); @(posedge clk) e = 0; endfunction
  function void f3(); wait (e) e = 0; endfunction
  function void f4(); fork e = 0; join endfunction
  function void f5(); fork e = 0; join_any endfunction
  function void f6(); wait fork; endfunction
  function void f7(); fork e = 0; join_none endfunction
endmodule
