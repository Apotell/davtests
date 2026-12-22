primitive ctl (o, a, b);   // control: legal combinational UDP
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
module top;
  primitive in_mod (o, a);   // ILLEGAL: UDP between module and endmodule
    output o;
    input a;
    table
      0 : 0;
    endtable
  endprimitive
endmodule
