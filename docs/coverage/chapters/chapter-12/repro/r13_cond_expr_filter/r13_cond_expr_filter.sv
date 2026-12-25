module top;
  typedef union tagged { int a; int b; } u;
  u tmp;
  int w;
  initial begin
    if (tmp matches tagged b .m &&& (w > 0)) w = 1;
    w = tmp matches tagged b .k ? 1 : 0;
    w = tmp matches tagged b .j &&& (w > 0) ? 1 : 0;
  end
endmodule
