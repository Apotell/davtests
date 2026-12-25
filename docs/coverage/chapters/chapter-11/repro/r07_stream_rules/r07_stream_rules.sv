module top;
  int a, b, c;
  int j;
  bit [99:0] d;
  logic [31:0] x;
  initial begin
    j = {>>{a, b, c}};
    {>>{a, b, c}} = 23'b1;
    x = {<<0{a}};
    x = {<<{a}} + 1;
    d = {>>{a, b, c}};
    {>>{a, b, c}} = 96'b1;
    x = {<<8{a}};
  end
endmodule
// line 7: illegal, the 96-bit stream is wider than the 32-bit target (11.4.14)
// line 8: illegal, the 23-bit source has too few bits for the 96-bit unpack (11.4.14.3)
// line 9: illegal, slice size zero (11.4.14.2)
// line 10: illegal, a streaming concatenation used as an operand without a cast (11.4.14)
// lines 11-13: control, legal
