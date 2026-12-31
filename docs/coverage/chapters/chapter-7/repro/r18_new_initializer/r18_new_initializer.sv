module top;
  int d[];
  int src[4];
  string s[3];
  initial begin
    d = new[4](src); // control: assignment compatible
    d = new[4](s);   // 7.5.1: string elements for an int dynamic array
  end
endmodule
