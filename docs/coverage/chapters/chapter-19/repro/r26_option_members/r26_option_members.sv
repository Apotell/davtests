module top(input logic clk);
  bit [3:0] a;
  covergroup cg @(posedge clk);
    cp : coverpoint a;
    x : cross cp, a;
  endgroup
  cg c = new;
  string s;
  int w;
  initial begin
    c.option.comment = "A comment";             // legal
    c.cp.option.weight = 3;                     // legal
    cg::type_option.comment = "All cg";         // legal
    cg::cp::type_option.weight = 3;             // legal
    s = c.option.name;                          // legal
    w = c.cp.option.auto_bin_max;               // legal
    w = c.x.option.cross_num_print_missing;     // legal
    c.option.per_instance = 0;                  // error: definition only
    c.cp.option.auto_bin_max = 4;               // error: definition only
    cg::type_option.strobe = 0;                 // error: definition only
    w = c.cp.option.cross_num_print_missing;    // error: not a coverpoint member
    w = c.x.option.auto_bin_max;                // error: not a cross member
  end
endmodule
