program prg;
  primitive in_prg (o, a);   // ILLEGAL: UDP between program and endprogram
    output o;
    input a;
    table
      0 : 0;
    endtable
  endprimitive
endprogram
