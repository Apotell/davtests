class A;
  const int c;
  function new(int v);
    c = v;
  endfunction
  function void f();
    c = 1;
  endfunction
endclass
class B;
  const int g = 1;
  function new();
    g = 2;
  endfunction
endclass
class D;
  const int e[2];
  function new();
    e[0] = 1;
  endfunction
endclass
// line 4: legal, the one assignment of instance constant c in its constructor (8.19)
// line 7: control, illegal: c assigned outside the constructor
// line 13: control, illegal: global constant g assigned outside its declaration
// line 19: element of instance constant e assigned in the constructor
