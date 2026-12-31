module top;
  int a[int];
  int w[*];
  int q[$];
  initial begin
    q = a.find_index with (item > 0);      // control: legal
    q = w.find_index with (item > 0);      // 7.8.1, 7.12.1: not allowed on a wildcard index type
    q = w.find with (item > 0);            // 7.12.1: not allowed on a wildcard index type
    q = w.find with (item.index > 0);      // 7.12.4: not allowed on a wildcard index type
  end
endmodule
