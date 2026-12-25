class cbase #(int b = 20);
endclass
class cext extends cbase #(5);
endclass
module top;
  class base_cls #(int b = 20);
  endclass
  class ext_cls extends base_cls #(5);
  endclass
  class pext_cls #(int e = 25) extends base_cls #(6);
  endclass
  interface class ibase #(type T = logic);
  endclass
  interface class iext extends ibase #(string);
  endclass
  base_cls #(7) h;
endmodule
// line 3: in the compilation unit, cext extends the specialization cbase #(5) (8.25)
// line 8: in a module, ext_cls extends the specialization base_cls #(5)
// line 10: in a module, a parameterized class extends the specialization base_cls #(6)
// line 14: in a module, an interface class extends the specialization ibase #(string)
// line 16: control, a handle of the specialization base_cls #(7)
