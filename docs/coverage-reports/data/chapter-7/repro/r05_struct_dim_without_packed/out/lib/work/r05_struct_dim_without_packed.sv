module top;
  struct packed { bit a; } [3:0] ok; // control: legal
  struct { bit a; } [3:0] bad;       // 7.2 footnote 17: packed dimension needs the packed keyword
endmodule
