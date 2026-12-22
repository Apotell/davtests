module top();
  typedef enum {start=10, step[3], stop[5:4]} E;
  E e;
  initial begin
    e = step0;
    e = step2;
    e = stop5;
    e = stop4;
    e = step;
    e = stop;
  end
endmodule
