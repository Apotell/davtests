module top;
  logic a, b;
  final #5 a = 1;
  final begin
    @(b) $display("b changed");
  end
  final $display("done");
endmodule
// line 3: illegal, a delay control in a final procedure (9.2.3: only statements allowed in a function)
// line 5: illegal, an event control in a final procedure (9.2.3)
// line 7: control, legal: a system task call
