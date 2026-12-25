class my_mb extends mailbox;
endclass
class my_sem extends semaphore;
endclass
module top;
  my_mb m = new;
  my_sem s = new(1);
  initial begin
    m.put(1);
    s.get();
  end
endmodule
