module top(input logic clk);
  int a, b, covered, total;
  real r;
  covergroup cg(int xb, ref int x) @(posedge clk);
    cx : coverpoint x { bins xbins[] = { [0:xb] }; }
    cxx : cross cx, b;
  endgroup
  cg cv1 = new(1, a);
  initial begin
    cv1.sample();                                   // legal
    r = cv1.get_coverage();                         // legal
    r = cv1.get_inst_coverage(covered, total);      // legal
    r = cv1.cx.get_inst_coverage(covered, total);   // legal
    r = cg::cx::get_coverage(covered, total);       // legal
    r = cg::get_coverage();                         // legal
    cv1.set_inst_name("cv1");                       // legal
    cv1.cx.start();                                 // legal
    cv1.cxx.stop();                                 // legal
    r = cg::get_inst_coverage();                    // error: needs the . operator
    cv1.cx.sample();                                // error: covergroup only
    cv1.cx.set_inst_name("x");                      // error: covergroup only
  end
endmodule
