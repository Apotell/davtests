class C;
  function int f(); return 1; endfunction
endclass
module top;
  mailbox m = new;
  semaphore s = new;
  C c = new;
  int x;
  initial begin
    m.try_put(1);
    m.try_get(x);
    s.try_get(1);
    m.num();
    c.f();
  end
endmodule
