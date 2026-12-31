class C; endclass
class D; endclass
module top;
  int s[string];
  int c[C];
  C ci;
  D di;
  initial begin
    s["a"] = 1; // control: string index
    c[ci] = 1;  // control: class index
    s[5] = 1;   // 7.8.2: other types are illegal
    c[di] = 1;  // 7.8.3: any other type is illegal
    c[3] = 1;   // 7.8.3: any other type is illegal
  end
endmodule
