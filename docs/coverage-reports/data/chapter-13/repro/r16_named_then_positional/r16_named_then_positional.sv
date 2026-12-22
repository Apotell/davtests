module top;
  function int fun(int j = 1, string s = "no"); return j; endfunction
  int x;
  initial begin
    x = fun(2, .s("yes"));
    x = fun(.s("yes"), 2);
  end
endmodule
