interface class IA;
  pure virtual function bit f();
endclass
interface class IB;
  pure virtual function string f();
endclass
class C implements IA, IB;
  virtual function bit f(); return 0; endfunction
endclass
// line 7-8: illegal, C::f returns bit, so it is not a valid override of IB::f, which returns string (8.26.6.1)
