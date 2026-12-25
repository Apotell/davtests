module top (input a, input [3:0] n, output q, q2, q3);
  specparam sp = 3;
  parameter P = 2;
  int v = 5;
  specify
    (a => q) = sp;                                 // 6 control: specparam
    (a => q2) = 1.5;                               // 7 control: real literal
    (a => q3) = v;                                 // 8 illegal: a variable is not a constant expression
  endspecify
endmodule
