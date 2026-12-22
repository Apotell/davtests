module top;
  int r;
  function automatic int fa();
    int a = 1;
    return a;
  endfunction
  function int fs();
    static int b = 1;
    return b;
  endfunction
  initial begin
    r = fs.b;
    r = fa.a;
  end
endmodule
