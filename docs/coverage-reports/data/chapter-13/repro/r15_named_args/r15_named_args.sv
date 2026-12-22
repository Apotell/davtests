module top;
  function int fun(int j = 1, string s = "no"); return j; endfunction
  function int g(int a, int b); return a; endfunction
  int x;
  initial begin
    x = fun(2, .s("yes"));
    x = g(.a(1));
    x = g(.a(1), .c(2));
    x = fun(.s(), .j());
  end
endmodule
