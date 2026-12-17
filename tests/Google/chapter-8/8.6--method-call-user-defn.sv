/*
:name: method_call_user_defn
:description: A call of a method the user declared is user-defined; a call of a built-in method is not
:tags: 8.6 6.16 7.10 15.4 18.6
:top_module: m
*/

class C;
  rand int r;
  function int f(); return 1; endfunction
  task t(); endtask
  function void pre_randomize(); endfunction
endclass

module m;
  C       c = new;
  int     q[$];
  string  s;
  mailbox mb = new;
  int     x;
  initial begin
    x = c.f();
    c.t();
    c.pre_randomize();
    x = q.size();
    x = s.len();
    void'(c.randomize());
    mb.put(1);
  end
endmodule
