module top;
  event e1, e2;
  initial wait_order(e1, e2);
endmodule
