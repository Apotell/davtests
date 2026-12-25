module top;
  int v;
  program p;
    task tp();
    endtask
    function int fp();
      return 1;
    endfunction
  endprogram
  task tm();
  endtask
  function int fm();
    return 2;
  endfunction
  program q;
    int a;
    initial begin
      tm();
      a = fm();
      p.tp();
      a = p.fp();
    end
  endprogram
  initial begin
    p.tp();
    v = p.fp();
  end
endmodule
