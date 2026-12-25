interface ifc;
  primitive in_ifc (o, a);   // ILLEGAL: UDP between interface and endinterface
    output o;
    input a;
    table
      0 : 0;
    endtable
  endprimitive
endinterface
