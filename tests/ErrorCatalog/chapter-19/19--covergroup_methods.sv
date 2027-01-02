/*
:name: covergroup_methods
:description: IEEE 1800-2023 Table 19-5 predefined coverage methods
:tags: 19.8 19.9
*/

// Google has no coverage of any of the six predefined coverage methods -- the only
// ".start(" calls under tests/Google are UVM sequence starts, not covergroup ones -- so
// this file is their whole coverage.
//
// The instance is deliberately never constructed. Binding these methods is a static,
// declared-type question, and calling new() would only add the unrelated
// constructor-binding gap to the golden.

module top();
  bit clk;
  bit [3:0] a, b;
  real r;

  covergroup cg1 @(posedge clk);
    cp_a : coverpoint a;
    cp_b : coverpoint b;
    x_ab : cross cp_a, cp_b;
  endgroup

  cg1 inst;

  initial begin
    inst.sample();                     // Table 19-5: void sample()
    inst.start();                      // Table 19-5: void start()
    inst.stop();                       // Table 19-5: void stop()
    r = inst.get_coverage();           // Table 19-5: real get_coverage()
    r = inst.get_inst_coverage();      // Table 19-5: real get_inst_coverage()
    inst.set_inst_name("top.inst");    // Table 19-5: void set_inst_name(string)
  end
endmodule

// IEEE 1800-2023 19.8: methods of coverpoints and crosses, calls through '::' and the optional arguments.
module receivers(input logic clk);
  bit [3:0] a, b;
  int covered, total;
  real r;

  covergroup cg2 @(posedge clk);
    cp_a : coverpoint a;
    x_ab : cross cp_a, b;
  endgroup

  cg2 inst2;

  initial begin
    r = inst2.get_coverage(covered, total);       // covergroup, with arguments
    r = inst2.get_inst_coverage(covered, total);  // covergroup, with arguments
    r = cg2::get_coverage();                      // covergroup type
    r = inst2.cp_a.get_inst_coverage();           // coverpoint
    inst2.cp_a.start();                           // coverpoint
    inst2.cp_a.stop();                            // coverpoint
    r = inst2.x_ab.get_inst_coverage();           // cross
    inst2.x_ab.start();                           // cross
    inst2.x_ab.stop();                            // cross
    r = cg2::cp_a::get_coverage();                // coverpoint type
    r = cg2::get_inst_coverage();                 // illegal: needs an instance
    inst2.cp_a.sample();                          // illegal: covergroup only
    inst2.x_ab.sample();                          // illegal: covergroup only
    inst2.cp_a.set_inst_name("point");            // illegal: covergroup only
    inst2.x_ab.set_inst_name("cross");            // illegal: covergroup only
  end
endmodule
