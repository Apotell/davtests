module test();

reg illegal[0];

endmodule // test

// 7.4.2: [size] means [0:size-1], and the size is a positive constant.
module negative_size();
  logic b[-1];
endmodule

module localparam_size();
  localparam int N = 0;
  logic c[N];
endmodule

module legal_size();
  logic d[1];
endmodule
