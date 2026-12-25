module top (input a, output out, out2);
  function bit f(bit x); return x; endfunction
  specify
    if (a) (a => out) = 1;                         // 4 control
    if (f(a)) (a => out2) = 1;                     // 5 illegal (interpretation): a function call is not an allowed operand
  endspecify
endmodule
