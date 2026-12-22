module top(input logic clk);
  logic [7:0] a;
  real r;
  string s;
  covergroup cg @(posedge clk);
    cp1 : coverpoint a;                                 // legal
    bit [3:0] cp2 : coverpoint a;                       // legal: explicit type
    real cp3 : coverpoint r { bins b = {[0.0:1.0]}; }   // legal
    cp4 : coverpoint r { bins b = {[0.0:1.0]}; }        // legal: inferred real
    string cp5 : coverpoint s;                          // error: string type
    cp6 : coverpoint s;                                 // error: inferred string
    real cp7 : coverpoint r;                            // error: real, no bins
    cp8 : coverpoint r;                                 // error: real, no bins
    int cp9 : coverpoint s;                             // error: string to int
  endgroup
  cg c = new;
endmodule
