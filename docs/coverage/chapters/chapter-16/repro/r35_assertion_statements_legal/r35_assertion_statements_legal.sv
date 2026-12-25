module top;
  logic clk, a, b;
  default clocking @(posedge clk); endclocking
  r1: restrict property (a);
  c1: cover sequence (a ##1 b) $display("seen");
  m1: assume property (a |=> b) else $error("bad");
  d1: assert #0 (a) else $error("deferred");
  function automatic void check(logic v);
    f1: assert final (v);
  endfunction
  task automatic wait_ab();
    e1: expect (a ##1 b) else $error("expect");
  endtask
  always @(posedge clk) begin
    p1: assert property (a |-> b);
  end
endmodule
