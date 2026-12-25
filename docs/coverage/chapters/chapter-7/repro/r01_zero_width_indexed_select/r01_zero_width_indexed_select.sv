module top;
  bit [7:0] a, b;
  parameter integer c = 0;
  parameter integer d = 2;
  initial begin
    b[4+:d] = a[1+:d]; // control: width 2, legal
    b[4+:c] = a[1+:c]; // width 0 through a parameter (11.5.1)
    b[4+:0] = a[1+:0]; // width 0 as a literal (11.5.1)
  end
endmodule
