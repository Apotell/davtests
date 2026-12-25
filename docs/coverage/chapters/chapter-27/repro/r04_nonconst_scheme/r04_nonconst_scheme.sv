module m (input logic s);
  int n = 2;
  parameter int P = 1;
  if (P) begin : ok
    logic a;
  end
  if (s) begin : g
    logic b;
  end
  for (genvar i = 0; i < n; i++) begin : f
    logic c;
  end
endmodule
