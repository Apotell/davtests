module dut();

typedef struct packed {
  logic a;
  logic b;
} typedef_struct;

typedef_struct c;
logic test = 1'b1;
assign c = '{
  a : test == 1'b1 ? 1'b0 : 1'b1,
  b : 1'b1 ? 1'b1 : 1'b0
};

typedef struct packed {
  logic b;
  typedef_struct inner;
} outer_struct;

outer_struct o;
assign o = '{b : 1'b0, inner : '{a : 1'b1, b : 1'b0}};

typedef_struct arr [2];
assign arr[1] = '{a : 1'b1, b : 1'b1};

endmodule
