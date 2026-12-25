module top;
  int i1, i2, i3;
  covergroup cg(ref int x, ref int y, input int c);
    coverpoint x;                 // legal: coverpoint x
    x : coverpoint y;             // error: label x already exists
    b : coverpoint y;             // legal
    cx : coverpoint x;            // legal
    option.weight = c;            // legal
    bit [7:0] d : coverpoint y[31:24];   // legal
    e : coverpoint x {
      option.weight = 2;          // legal
    }
    cross x, y {                  // legal: implicit coverpoint y
      option.weight = c;
    }
    b : cross y, x;               // error: label b already exists
  endgroup
  cg c1 = new(i1, i2, i3);
endmodule
