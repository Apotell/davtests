module top;
  semaphore s = new(2);
  int ok;
  initial begin
    s.get(2);
    s.put(2);
    ok = s.try_get(1);
    s.get();
    s.put();
  end
endmodule
