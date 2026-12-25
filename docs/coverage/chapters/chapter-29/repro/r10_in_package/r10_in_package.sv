package pkg;
  primitive in_pkg (o, a);   // ILLEGAL: UDP in a package
    output o;
    input a;
    table
      0 : 0;
    endtable
  endprimitive
endpackage
