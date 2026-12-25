module top(input logic clk);
  int v;
  int g;
  function automatic int f_ok(int x);
    return x + 1;
  endfunction
  function automatic int f_cref(const ref int x);
    return x;
  endfunction
  function automatic int f_ref(ref int x);
    return x;
  endfunction
  function automatic int f_out(int x, output int y);
    y = x;
    return x;
  endfunction
  covergroup cg(int lim, ref int rv) @(posedge clk);
    coverpoint v {
      bins b1 = {[0:f_ok(lim)]};      // legal
      bins b2 = {[0:f_cref(lim)]};    // legal: const ref
      bins b3 = {[0:f_ref(lim)]};     // error: ref argument
      bins b4 = {[0:f_out(lim, g)]};  // error: output argument
      bins b5 = {[0:g]};              // error: non-constant variable
      bins b6 = {[0:rv]};             // error: ref formal
    }
  endgroup
  cg c = new(3, v);
endmodule
