class c;
  rand int a;
  constraint ca { a > 0; }
endclass
module top;
  c o = new;
  int m;
  initial begin
    o.a.rand_mode(0);               // 9: task form
    m = o.a.rand_mode();            // 10: function form (control)
    o.ca.constraint_mode(1);        // 11: task form
    m = o.ca.constraint_mode();     // 12: function form (control)
  end
endmodule
