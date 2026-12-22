interface class J;
  class N;
  endclass
endclass
interface class K;
  typedef int t;
  parameter int P = 1;
  pure virtual function void g();
endclass
// line 2: illegal, a nested class in an interface class (8.26)
// line 5-9: control, legal: type, parameter and pure virtual method
