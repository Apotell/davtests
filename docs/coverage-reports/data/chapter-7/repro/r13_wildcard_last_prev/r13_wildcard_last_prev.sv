module top;
  int s[string];
  int w[*];
  string k;
  int i;
  initial begin
    void'(s.last(k));  // control: legal
    void'(w.last(i));  // 7.9.5: not allowed on a wildcard index type
    void'(w.prev(i));  // 7.9.7: not allowed on a wildcard index type
  end
endmodule
