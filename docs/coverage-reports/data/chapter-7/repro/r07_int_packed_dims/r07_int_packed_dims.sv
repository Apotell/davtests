module top;
  bit [3:0][7:0] ok; // control: legal
  int [3:0] bad;     // 7.4.1: predefined-width integer types shall not have packed dimensions
endmodule
