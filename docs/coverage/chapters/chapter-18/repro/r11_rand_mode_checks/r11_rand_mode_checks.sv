class c;
  rand int a;
  int nr;
  constraint ca { a > 0; }
endclass
module top;
  c o = new;
  initial begin
    o.nr.rand_mode(0);              // 9: error, nr is not rand or randc
    o.nosuch.constraint_mode(0);    // 10: error, no such constraint
    o.a.rand_mode(0);               // 11: legal (control)
    o.ca.constraint_mode(0);        // 12: legal (control)
  end
endmodule
