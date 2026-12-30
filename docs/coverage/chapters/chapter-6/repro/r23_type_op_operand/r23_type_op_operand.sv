module sub(); int v; endmodule
module top();
  class K; int f; endclass
  sub u();
  int i;
  int dyn[];
  int q[$];
  int fixed[4];
  K obj;
  var type(u.v) h;
  var type(dyn[0]) e;
  var type(q[1:2]) g;
  var type(obj.f) m;
  var type(i++) f;
  var type(fixed[1]) ok1;
  var type(dyn) ok2;
endmodule
