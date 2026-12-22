class c;
  rand int a;
  int lim;
endclass
module top;
  c o = new;
  int ok;
  initial begin
    ok = o.randomize() with { this.a < 10; };     // 9: legal, this is the class of o
    ok = o.randomize() with { a < lim; };         // 10: legal (control)
  end
endmodule
