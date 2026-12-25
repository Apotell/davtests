interface bus_if(input logic clk);
  logic [7:0] data;
  clocking cb @(posedge clk);
    input data;
  endclocking
  modport tb(clocking cb);
endinterface
