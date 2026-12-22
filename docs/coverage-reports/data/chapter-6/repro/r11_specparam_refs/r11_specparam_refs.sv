module top(input a, output b);
  specparam d = 3;
  specparam d2 = d + 1;
  integer z;
  initial z = d;
  specify
    (a => b) = d2;
  endspecify
  assign b = a;
endmodule
