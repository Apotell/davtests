module top;
  event e1, e2, e3, done;
  bit b;
  initial begin
    e2 = e1;
    e3 = null;
    b = (e1 == e2);
    b = (e1 != null);
    b = (e1 === e2);
    b = (e1 !== null);
    if (e1) b = 1;
    wait (done.triggered);
    ->> #5 e1;
    ->> @(e2) e1;
    wait_order(e1, e2, done) b = 1; else b = 0;
  end
endmodule
