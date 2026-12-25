module top;
  typedef union tagged { struct { bit [3:0] val1, val2; } a; int b; } u;
  u tmp;
  int w;
  initial begin
    case (tmp) matches
      tagged a '{.v, 0} : $display("%d", v);
      tagged b .n : $display("%d %d", n, w);
    endcase
    if (tmp matches tagged b .m) $display("%d", m);
  end
endmodule
