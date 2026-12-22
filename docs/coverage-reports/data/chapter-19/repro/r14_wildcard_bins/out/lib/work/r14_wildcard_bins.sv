module top(input logic clk);
  bit [3:0] v;
  real r;
  covergroup cg @(posedge clk);
    coverpoint v {
      wildcard bins g12_15 = { 4'b11?? };     // legal
      wildcard bins t = (4'b000x => 4'b001x); // legal: wildcard transition
      bins xz = { 4'b10xz };                  // legal: 4-state value
    }
    cpr : coverpoint r {
      bins ok = {[0.0:1.0]};
      wildcard bins w = { [2.0:3.0] };        // error: wildcard on real
    }
  endgroup
  cg c = new;
endmodule
