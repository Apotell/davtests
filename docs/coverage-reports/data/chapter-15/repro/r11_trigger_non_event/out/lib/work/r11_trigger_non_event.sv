module top;
  int i;
  event e;
  initial begin
    -> i;
    ->> i;
    wait (i.triggered);
    wait_order(e, i);
    -> e;
  end
endmodule
