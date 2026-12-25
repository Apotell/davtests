module top;
  union packed { bit [7:0] a; bit [7:0] b; } ok; // control: same size
  union packed { bit [7:0] a; bit [3:0] b; } bad; // 7.3.1: hard packed members shall be the same size
endmodule
