module top;
  logic clk, clk2, a, b;
  clocking cb @(posedge clk);
    sequence s1; @(posedge clk) a ##1 b; endsequence
    property p2; a |=> @(posedge clk2) b; endproperty
    property p_ok; a |=> b; endproperty
  endclocking
endmodule
