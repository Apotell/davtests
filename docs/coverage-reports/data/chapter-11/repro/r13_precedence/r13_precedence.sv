module top;
  int a, b, c, d, e, x;
  initial begin
    x = a + b * c;
    x = a - b - c;
    x = a ** b ** c;
    x = a ? b : c ? d : e;
    x = a | b & c;
    x = a == b < c;
  end
endmodule
// legal; the definition model must group line 4 as a+(b*c), line 5 as (a-b)-c, line 6 as (a**b)**c,
// line 7 as a?b:(c?d:e), line 8 as a|(b&c), line 9 as a==(b<c) (11.3.2)
