module low;
  int r;
  initial begin
    r = v;
    r = nosuch;
  end
  function int f2();
    return v;
  endfunction
endmodule
module top;
  int v;
  low l();
endmodule
