module top(input logic clk);
  bit [3:0] a_var, b_var;
  covergroup g1(int w) @(posedge clk);
    type_option.comment = "Coverage model";   // legal
    type_option.strobe = 1;                   // legal
    type_option.merge_instances = 1;          // legal
    type_option.real_interval = 0.5;          // legal
    a : coverpoint a_var {
      type_option.weight = 3;                 // legal
      type_option.strobe = 1;                 // error: covergroup only
    }
    b : coverpoint b_var {
      type_option.weight = w;                 // error: not constant
    }
    c : cross a, b {
      type_option.merge_instances = 1;        // error: covergroup only
      type_option.real_interval = 2.0;        // error: not a cross option
    }
  endgroup
  g1 gi = new(2);
endmodule
