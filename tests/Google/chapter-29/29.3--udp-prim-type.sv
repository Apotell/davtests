/*
:name: udp_prim_type
:description: A UDP instance names its definition and takes its primitive type, whether the UDP is declared before or after the instance; legal UDP definitions (29.3-29.7, 29.9) and UDP instances (29.8) in module top
:tags: 29.2 29.3 29.3.2 29.3.6 29.4 29.5 29.6 29.7 29.8 29.9 37.35 37.36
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

// 29.4: combinational multiplexer, full and abbreviated tables.
primitive multiplexer (mux, control, dataA, dataB);
  output mux;
  input control, dataA, dataB;
  table
    // control dataA dataB : mux
    0 1 0 : 1 ;
    0 1 1 : 1 ;
    0 1 x : 1 ;
    0 0 0 : 0 ;
    0 0 1 : 0 ;
    0 0 x : 0 ;
    1 0 1 : 1 ;
    1 1 1 : 1 ;
    1 x 1 : 1 ;
    1 0 0 : 0 ;
    1 1 0 : 0 ;
    1 x 0 : 0 ;
    x 0 0 : 0 ;
    x 1 1 : 1 ;
  endtable
endprimitive

primitive mux_abbrev (output mux, input control, dataA, dataB);
  table
    0 1 ? : 1 ;
    0 0 ? : 0 ;
    1 ? 1 : 1 ;
    1 ? 0 : 0 ;
    x 0 0 : 0 ;
    x 1 1 : 1 ;
  endtable
endprimitive

// 29.5: level-sensitive latch.
primitive latch (q, clock, data);
  output q; reg q;
  input clock, data;
  table
    0 1 : ? : 1 ;
    0 0 : ? : 0 ;
    1 ? : ? : - ;
  endtable
endprimitive

// 29.6: rising-edge D flip-flop.
primitive d_edge_ff (q, clock, data);
  output q; reg q;
  input clock, data;
  table
    (01) 0 : ? : 0 ;
    (01) 1 : ? : 1 ;
    (0?) 1 : 1 : 1 ;
    (0?) 0 : 0 : 0 ;
    (?0) ? : ? : - ;
    ? (??) : ? : - ;
  endtable
endprimitive

// 29.6: transitions left unspecified default to x; the definition is legal.
primitive edge_unspec (q, clk, d);
  output q; reg q;
  input clk, d;
  table
    (01) 0 : ? : 0 ;
    (01) 1 : ? : 1 ;
  endtable
endprimitive

// 29.7: sequential UDP with an initial statement.
primitive srff (q, s, r);
  output q; reg q;
  input s, r;
  initial q = 1'b1;
  table
    1 0 : ? : 1 ;
    f 0 : 1 : - ;
    0 r : ? : 0 ;
    0 f : 0 : - ;
    1 1 : ? : 0 ;
  endtable
endprimitive

// 29.9: level-sensitive and edge-sensitive entries in one table.
primitive jk_edge_ff (q, clock, j, k, preset, clear);
  output q; reg q;
  input clock, j, k, preset, clear;
  table
    ? ? ? 0 1 : ? : 1 ;
    ? ? ? * 1 : 1 : 1 ;
    ? ? ? 1 0 : ? : 0 ;
    ? ? ? 1 * : 0 : 0 ;
    r 0 0 0 0 : 0 : 1 ;
    r 0 0 1 1 : ? : - ;
    r 0 1 1 1 : ? : 0 ;
    r 1 0 1 1 : ? : 1 ;
    r 1 1 1 1 : 0 : 1 ;
    r 1 1 1 1 : 1 : 0 ;
    f ? ? ? ? : ? : - ;
    b * ? ? ? : ? : - ;
    b ? * ? ? : ? : - ;
  endtable
endprimitive

// 29.3: an attribute instance before primitive and an end label.
(* cell_kind = "inv" *) primitive inv_lbl (output o, input a);
  table
    0 : 1 ;
    1 : 0 ;
  endtable
endprimitive : inv_lbl

// 29.3.6: the table symbols in the fields they are permitted in, in either case.
primitive symbols (output reg q, input a, b);
  table
    (01) 0 : 0 : 1 ;
    (10) X : 1 : 0 ;
    (0x) B : ? : - ;
    R 1 : x : 1 ;
    F 1 : X : 0 ;
    P x : 0 : 0 ;
    N 0 : 1 : 1 ;
    * 1 : b : - ;
    b ? : B : x ;
  endtable
endprimitive

// 29.3.2: 10 inputs for a combinational UDP, 9 for a sequential one.
primitive and10 (output o, input a0, a1, a2, a3, a4, a5, a6, a7, a8, a9);
  table
    1 1 1 1 1 1 1 1 1 1 : 1 ;
    0 ? ? ? ? ? ? ? ? ? : 0 ;
  endtable
endprimitive

primitive seq9 (output reg q, input c, d1, d2, d3, d4, d5, d6, d7, d8);
  table
    r 1 1 1 1 1 1 1 1 : ? : 1 ;
    r 0 ? ? ? ? ? ? ? : ? : 0 ;
  endtable
endprimitive

// 29.2, 29.8: UDP instances, used like gate instances.
module top (input c, s, r, a, b, output y1, y2, y3, y4, output [3:0] y5);
  wire w1, w2;
  multiplexer m1 (y1, s, a, b);                       // named
  multiplexer (y2, s, a, b);                          // unnamed
  srff #(2, 3) ff1 (y3, s, r);                        // two delays
  mux_abbrev (strong0, pull1) #5 m2 (y4, s, a, b);    // drive strength and delay
  latch l1 (w1, c, a), l2 (w2, c, b);                 // two instances in one statement
  inv_lbl i5 [3:0] (y5, a);                           // array of instances
endmodule
