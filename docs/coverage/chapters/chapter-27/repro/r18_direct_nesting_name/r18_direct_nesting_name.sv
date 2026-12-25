module m_bad #(parameter int P = 1, Q = 0) ();
  logic u1;
  if (P == 1)
    if (Q == 0) begin : u1
      logic a;
    end
endmodule
module m_ok #(parameter int P = 1, Q = 0) ();
  logic u1;
  if (P == 1) begin : outer
    if (Q == 0) begin : u1
      logic a;
    end
  end
endmodule
