class :final A;
endclass
class B extends A;
endclass
class P;
endclass
class Q extends P;
endclass
// line 1: legal, a class specified as final (8.13)
// line 3: illegal, extends a class specified as final (8.13)
// line 7: control, legal
