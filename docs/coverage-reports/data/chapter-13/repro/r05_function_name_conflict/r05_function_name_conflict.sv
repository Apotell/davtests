module top;
  function int f(); return 1; endfunction
  int f;
  function int g();
    int g;
    return 1;
  endfunction
  function int h();
    int k;
    return k;
  endfunction
endmodule
