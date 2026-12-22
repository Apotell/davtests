class C;
  rand int a;
  function void h();
    void'(this.randomize());
  endfunction
endclass
module top;
  C c;
  initial begin
    c = new;
    c.srandom(1);
  end
endmodule
// line 4 and 11: legal calls of the built-in class methods randomize and srandom (18.6, 18.13)
// run without -nobuiltin; the undefined_class_member program passes -nobuiltin
