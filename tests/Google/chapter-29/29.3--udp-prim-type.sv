/*
:name: udp_prim_type
:description: A UDP instance names its definition and takes its primitive type, whether the UDP is declared before or after the instance
:tags: 29.3 29.8 37.35 37.36
:top_module: m
*/

primitive dff_before (output reg q, input clk, d);
  table
    r 0 : ? : 0 ;
    r 1 : ? : 1 ;
    f ? : ? : - ;
  endtable
endprimitive

primitive and_before (output o, input a, b);
  table
    0 ? : 0 ;
    ? 0 : 0 ;
    1 1 : 1 ;
  endtable
endprimitive

module m(input clk, d, a, b, output q1, o1, q2, o2);
  dff_before u1 (q1, clk, d);
  and_before u2 (o1, a, b);
  dff_after u3 (q2, clk, d);
  and_after u4 (o2, a, b);
endmodule

primitive dff_after (output reg q, input clk, d);
  table
    r 0 : ? : 0 ;
    r 1 : ? : 1 ;
    f ? : ? : - ;
  endtable
endprimitive

primitive and_after (output o, input a, b);
  table
    0 ? : 0 ;
    ? 0 : 0 ;
    1 1 : 1 ;
  endtable
endprimitive
