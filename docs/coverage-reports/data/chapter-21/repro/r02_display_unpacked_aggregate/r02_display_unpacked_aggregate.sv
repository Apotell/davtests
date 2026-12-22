module top;
  int a;
  int arr [3];
  byte bq [4];
  string s;
  initial begin
    $display(a);              // legal (control)
    $display(bq);             // legal: unpacked array of byte is a character string (control)
    $display(s);              // legal (control)
    $display(arr);            // illegal: unpacked array of int, no format specification
    $display("%d", arr);      // illegal: %d with an unpacked aggregate
  end
endmodule
