module top;
  int v, w;
  logic clk;
  covergroup cg1(int lo, int hi = 10);
    coverpoint v { bins b = {[lo:hi]}; }
  endgroup
  covergroup cg2(inout int x);    // error: inout formal
    coverpoint x;
  endgroup
  covergroup cg3(ref int y);      // legal: ref acts as const ref
    coverpoint y;
  endgroup
  covergroup cg4(ref logic ck) @(posedge ck);   // legal: event uses a formal
    coverpoint v;
  endgroup
  cg1 c1 = new(1);                // legal: hi has a default
  cg1 c2 = new();                 // error: lo has no default
  cg3 c3 = new(w);                // legal
  cg4 c4 = new(clk);              // legal
  int r;
  initial r = c1.lo;              // error: formal read by hierarchical name
endmodule
