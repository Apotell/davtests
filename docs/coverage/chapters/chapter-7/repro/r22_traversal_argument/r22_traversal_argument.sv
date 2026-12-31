module top;
  int m[string];
  string k;
  int i;
  initial begin
    void'(m.first(k)); // control: string argument
    void'(m.first(i)); // 7.9.8: int is not assignment compatible with a string index
  end
endmodule
