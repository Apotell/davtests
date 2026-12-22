module m (input logic clk, input logic a);
  if (1) begin : g
    logic [3:0] n;
    covergroup cg @(posedge clk);
      coverpoint n;
    endgroup
    property p_a;
      @(posedge clk) a |-> ##1 a;
    endproperty
    ap: assert property (p_a);
  end
endmodule
module m_let;
  if (1) begin : gl
    let inc(x) = x + 1;
  end
endmodule
