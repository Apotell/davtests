module top;
  function int f(int a);
    disable f;
    return a;
  endfunction
  function int g(int a);
    begin : blk
      disable blk;
    end
    return a;
  endfunction
endmodule
// line 3: illegal, disable of a function (9.6.2)
// line 8: control, legal: disable of a named block within a function (9.6.2)
