class c;
  rand int a;
  int b;
endclass
module top;
  c o = new;
  int ok;
  initial begin
    ok = o.randomize(a + 1);        // 9: error, expression as argument
    ok = o.randomize(b);            // 10: legal, makes b random for this call (control)
    ok = o.randomize() with { this.nosuch == 1; };  // 11: error, this.nosuch not in class c
  end
endmodule
