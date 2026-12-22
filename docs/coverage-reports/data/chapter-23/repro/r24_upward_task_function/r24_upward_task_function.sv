module low;
  int r;
  initial begin
    tk;
    r = top.v;
    r = fn();
  end
endmodule
module top;
  int v;
  task tk;
  endtask
  function int fn();
    return 1;
  endfunction
  low l();
endmodule
