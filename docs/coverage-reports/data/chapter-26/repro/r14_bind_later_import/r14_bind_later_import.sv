package p;
  int x;
  function int f();
    return 1;
  endfunction
endpackage
package p2;
  int x;
endpackage
module top1;
  import p::*;
  if (1) begin : b
    initial x = 1;       // 13 binds to p::x: the import of p2 follows
    import p2::*;        // 14
  end
endmodule
module top2;
  int y;
  if (1) begin : c
    initial y = f();     // 20 binds to top2's f: the import of p follows
    import p::*;         // 21
  end
  function int f();      // 23
    return 2;
  endfunction
endmodule
