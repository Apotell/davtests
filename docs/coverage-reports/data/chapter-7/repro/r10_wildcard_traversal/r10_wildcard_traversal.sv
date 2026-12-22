module top;
  int s[string];
  int w[*];
  string k;
  int i;
  initial begin
    void'(s.first(k)); // control: legal
    void'(w.first(i)); // 7.9.4: not allowed on a wildcard index type
    void'(w.next(i));  // 7.9.6: not allowed on a wildcard index type
  end
endmodule
