module top;
  logic a;
  initial cover (a) $display("hit"); else $display("miss");
endmodule
