module top(input logic clk);
  bit [3:0] a_var, b_var, d_var;
  covergroup g1(int w, string instComment) @(posedge clk);
    option.per_instance = 1;               // legal
    option.comment = instComment;          // legal
    option.goal = 90;                      // legal
    option.goal = 95;                      // error: goal set twice
    a : coverpoint a_var {
      option.auto_bin_max = 128;           // legal
      option.per_instance = 1;             // error: covergroup only
      option.cross_num_print_missing = 2;  // error: not a coverpoint option
      option.name = "a";                   // error: covergroup only
    }
    b : coverpoint b_var {
      option.weight = w;                   // legal
      option.get_inst_coverage = 1;        // error: covergroup only
    }
    d : coverpoint d_var {
      option.weight = -1;                  // error: negative weight
    }
    c1 : cross a, b {
      option.cross_retain_auto_bins = 1;   // legal
      option.auto_bin_max = 4;             // error: not a cross option
      option.detect_overlap = 1;           // error: not a cross option
    }
  endgroup
  g1 gi = new(2, "x");
endmodule
