primitive ctl2 (o, a, b);
  output o;
  input a, b;
  table
    0 0 : 0;
    1 1 : 1;
  endtable
endprimitive
module top;
  logic a, b;
  wire y1, y2, y3, y4, y5, y6, y7;
  wire [3:0] ya, yb;
  ctl2 i1 (y1, a, b);                    // CONTROL: named instance
  ctl2 (y2, a, b);                       // CONTROL: unnamed instance
  ctl2 #5 i3 (y3, a, b);                 // CONTROL: one delay
  ctl2 #(1, 2) i4 (y4, a, b);            // CONTROL: two delays
  ctl2 (strong0, weak1) i5 (y5, a, b);   // CONTROL: drive strength
  ctl2 i6 [3:0] (ya, a, b);              // CONTROL: array of instances
  ctl2 i7 (y6, a, b), i8 (y7, b, a);     // CONTROL: two instances in one statement
  and g6 [3:0] (yb, a, b);               // CONTROL: the same array of gates
endmodule
