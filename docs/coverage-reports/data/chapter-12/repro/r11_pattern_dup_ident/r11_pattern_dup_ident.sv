module top;
  typedef struct { int x, y; } s_t;
  s_t s;
  initial begin
    case (s) matches
      '{.p, .q} : $display(p, q);
      '{.v, .v} : $display(v);
    endcase
  end
endmodule
