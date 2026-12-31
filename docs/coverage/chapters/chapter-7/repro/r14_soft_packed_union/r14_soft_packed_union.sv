module top;
  typedef union packed { bit [7:0] a; bit [7:0] b; } ok_t;        // control: hard packed, same size
  typedef union soft packed { bit [7:0] a; bit [3:0] b; } soft_t; // 7.3.1: soft packed, sizes may differ
endmodule
