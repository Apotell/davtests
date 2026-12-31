module top;
  int d[];
  int aa[int];
  initial begin
    d.sort;  // control: legal on a dynamic array
    aa.sort; // 7.12.2: the ordering methods do not apply to associative arrays
  end
endmodule
