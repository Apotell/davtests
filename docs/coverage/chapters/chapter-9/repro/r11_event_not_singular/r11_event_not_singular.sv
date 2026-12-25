module top;
  int arr[4];
  initial @(arr) $display("x");
  initial @(arr[0]) $display("y");
endmodule
// line 3: illegal, an unpacked array is not a singular event expression (9.4.2)
// line 4: control, legal: one element
