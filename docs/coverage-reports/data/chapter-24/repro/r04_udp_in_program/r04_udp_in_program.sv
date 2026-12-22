primitive inv (output o, input i);
  table
    0 : 1;
    1 : 0;
  endtable
endprimitive
module top;
  wire o, i;
  program p;
    inv u1 (o, i);
    initial ;
  endprogram
endmodule
