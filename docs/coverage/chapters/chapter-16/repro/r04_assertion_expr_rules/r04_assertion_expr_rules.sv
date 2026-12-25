class C;
  int x;
  function int get(); return x; endfunction
endclass
module top;
  logic clk, a;
  C c = new;
  chandle h;
  int q, r;
  function int f_out(output int o); o = 1; return 1; endfunction
  function int f_ok(int i); return i; endfunction
  a1: assert property (@(posedge clk) c.x == 1);
  a2: assert property (@(posedge clk) c.get() == 1);
  a3: assert property (@(posedge clk) h != null);
  a4: assert property (@(posedge clk) f_out(q) > 0);
  a5: assert property (@(posedge clk) f_ok(r) > 0);
endmodule
