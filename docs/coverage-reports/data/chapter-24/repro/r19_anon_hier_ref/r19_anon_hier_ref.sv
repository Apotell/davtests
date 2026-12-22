module top;
  int y;
  program p;
    int x;
    initial ;
  endprogram
  program q;
    initial p.x = 2;
  endprogram
endmodule
program;
  function int g1();
    return top.y;
  endfunction
  function int g2();
    return top.p.x;
  endfunction
endprogram
