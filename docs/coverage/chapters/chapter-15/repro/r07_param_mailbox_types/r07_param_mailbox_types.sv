class C; endclass
module top;
  mailbox #(int) mi = new;
  C c;
  byte b;
  int i;
  initial begin
    mi.put(c);
    mi.get(c);
    mi.put(b);
    i = mi.try_get(b);
    mi.peek(b);
    mi.put(i);
    mi.get(i);
  end
endmodule
