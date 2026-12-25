module m #(parameter int P = 0) ();
  if (P == 0) begin : ok
    logic a;
  end
  else begin : ok
    logic b;
  end
  if (P == 0) begin : g
    logic c;
  end
  if (P == 1) begin : g
    logic d;
  end
endmodule
