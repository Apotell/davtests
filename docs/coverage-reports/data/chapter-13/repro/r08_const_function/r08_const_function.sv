module top;
  int gv;
  function int c2(int a); return a + gv; endfunction
  function int c3(int a); return a + top.gv; endfunction
  function int c4(int a); return a + $random; endfunction
  function int c6(int a); fork join_none return a; endfunction
  function int c5(int a); return a + 1; endfunction
  localparam P2 = c2(1);
  localparam P3 = c3(1);
  localparam P4 = c4(1);
  localparam P6 = c6(1);
  localparam P5 = c5(1);
endmodule
