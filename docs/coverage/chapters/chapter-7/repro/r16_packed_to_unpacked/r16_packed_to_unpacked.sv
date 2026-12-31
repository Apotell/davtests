module top;
  bit [7:0] pk;
  bit up[8];
  bit up2[8];
  initial begin
    up = up2; // control: unpacked to unpacked, legal
    up = pk;  // 7.6: packed to unpacked without a cast
  end
endmodule
