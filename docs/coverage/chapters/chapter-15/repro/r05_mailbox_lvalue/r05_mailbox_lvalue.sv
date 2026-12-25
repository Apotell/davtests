module top;
  mailbox m = new;
  int x, y, n;
  initial begin
    m.get(x + y);
    n = m.try_get(5);
    m.peek(x + 1);
    n = m.try_peek(3);
    m.get(x);
  end
endmodule
