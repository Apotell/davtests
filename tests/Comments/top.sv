`define LOG(msg) $display(msg); /* logged */

// The top module.
module top(input logic clk,  // the clock
           output logic y);
  `include "inc.svh"
  logic after_include;

  // Adds two numbers.
  // Returns their sum.
  function int add(int a, int b);
    return a + b;  // the sum
  endfunction

  logic [7:0] count;  // event counter

  assign y = clk & count[0];  /* masked */

  // alone between blank lines

  /* enable */ wire en = 1'b1;

  /* A block comment
     over two lines. */
  logic [3:0] state;

  initial begin
    count = 8'd0;  // reset the counter
    $display("start");  // say hello
    count = add(1, 2);  // call in an expression
    if (en)  // after the condition
      count = 8'd1;
    `LOG("top")
  end

  event done;  // signalled at the end
  nettype real rnet;
  rnet level;  // a user-defined nettype net

  child #(.W(8)) u_child();
endmodule

module child #(parameter int W = 1) ();
  logic [W-1:0] data;  // child data
endmodule
