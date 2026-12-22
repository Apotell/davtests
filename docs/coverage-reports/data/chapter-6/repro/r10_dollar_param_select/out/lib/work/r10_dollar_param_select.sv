module top();
  parameter p = $;
  logic [31:0] v;
  initial begin
    v[p:0] = 23;
    v[p] = 1;
  end
endmodule
