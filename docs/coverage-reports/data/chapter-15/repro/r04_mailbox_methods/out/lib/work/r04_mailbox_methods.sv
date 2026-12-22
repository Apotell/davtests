module top;
  mailbox m = new(4);
  int x, n;
  initial begin
    m.put(1);
    n = m.try_put(2);
    m.get(x);
    n = m.try_get(x);
    m.peek(x);
    n = m.try_peek(x);
    n = m.num();
  end
endmodule
