interface ifc;
  logic [3:0] s;
endinterface
module top(input logic clk);
  bit [7:0] v;
  int g;
  virtual ifc vi;
  clocking cb @(posedge clk);
    input v;
  endclocking
  function automatic int f_ok(int x);
    return x + 1;
  endfunction
  function int f_static(int x);
    int count;
    count++;
    return x + count;
  endfunction
  function automatic int f_global(int x);
    return x + g;
  endfunction
  covergroup cg(int lim) @(posedge clk);
    coverpoint v {
      bins b1 = {[0:f_ok(lim)]};          // legal
      bins b2 = {[0:f_static(lim)]};      // error: function keeps state
      bins b3 = {[0:f_global(lim)]};      // error: reads a non-constant variable
      bins b4 = {[0:$urandom]};           // error: non-constant system function
      bins b5 = {[0:$clog2(16)]};         // legal: constant system function
    }
    cpi : coverpoint vi.s;                // legal: virtual interface access
    cpc : coverpoint cb.v;                // legal: clocking block signal
  endgroup
  cg c = new(3);
endmodule
