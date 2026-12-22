module leaf;
  int x;
  task tk;
  endtask
  function int fn();
    return 1;
  endfunction
endmodule
module mid;
  leaf l();
  int y;
endmodule
module top;
  mid m();
  leaf arr [1:0] ();
  int r;
  initial begin
    r = m.l.x;
    r = top.m.l.x;
    r = $root.top.m.l.x;
    r = arr[1].x;
    m.l.tk;
    r = m.l.fn();
    r = m.y;
    r = m.l.nosuch;
  end
endmodule
