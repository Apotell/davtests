interface class I;
  pure virtual function void f();
endclass
class C implements I;
  virtual function void f(); endfunction
endclass
module top;
  I h;
  C c;
  initial begin
    c = new;
    h = c;
    void'(h.randomize());
    h.rand_mode(0);
    h.constraint_mode(0);
  end
endmodule
// line 13: control, legal: randomize with an interface class handle (8.26.9)
// lines 14-15: illegal, rand_mode and constraint_mode with an interface class handle (8.26.9)
