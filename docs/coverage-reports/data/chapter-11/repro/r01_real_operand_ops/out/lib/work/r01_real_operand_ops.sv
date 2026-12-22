module top;
  real r, s;
  int i;
  logic b;
  initial begin
    r = r % s;
    r = r & s;
    r = ~r;
    r = r << 1;
    b = &r;
    b = (r === s);
    b = (r ==? s);
    r %= 2.0;
    r <<= 1;
    r = r + s * 2.0 / s - s ** 2.0;
    b = (r < s) && !r;
    r++;
  end
endmodule
// lines 6-14: illegal, Table 11-1 allows % ~ << & (binary and reduction) === ==? %= <<= on integral operands only (11.3.1)
// lines 15-17: control, legal: + * / - ** < && ! ++ take real operands
