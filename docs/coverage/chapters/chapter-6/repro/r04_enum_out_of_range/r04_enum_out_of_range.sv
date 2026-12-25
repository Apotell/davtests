module top();
  enum bit [0:0] {a, b, c} alphabet;
  enum bit [1:0] {p=5} explicit_range;
  enum bit [1:0] {s0=3, s1} increment_max;
  enum bit [3:0] {bronze=5'h13, silver, gold=3'h5} medal4;
endmodule
