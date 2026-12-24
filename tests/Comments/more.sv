// More constructs a comment can describe.
class K;
  task run(); endtask
  function int get(); return 1; endfunction
endclass

package p;  // the package p
  int pv;
endpackage

module more(a, b);  // the module more
  input a;
  input b;
  // the generate loop
  for (genvar i = 0; i < 2; i++) begin : g
    logic w;
  end
  specify
    // the specify parameter
    specparam tRise = 1;
  endspecify
  // above the attribute
  (* keep *)
  logic kept;
  function int f(int x);  // the function f
    return x;
  endfunction
  /* a // inside a block comment */ logic in_block;
  // a /* inside */ a line comment
  logic in_line;
  string s = "// not a comment";
`ifdef NOT_DEFINED
  // in an inactive branch
  logic inactive;
`endif
`define SET(v) \
  v = 1; // sets v \
  v = 2;
  initial begin
    K k;
    int r;
    k = new;
    k.run();  // a method call
    void'(k.get());  // a void cast call
    case (r)
      // the first case item
      1: r = 2;
      default: r = 3;
    endcase
    `SET(r)
  end
endmodule
`ifdef NOT_DEFINED_EITHER
`define DEAD 1 /* in a define not compiled */
`endif
module more2(input logic clk);
  function int nf;  // the function nf
    input int a;
    return a;
  endfunction
  task automatic t(int a); endtask
  covergroup cg @(posedge clk);  // the covergroup cg
    coverpoint clk;
  endgroup
  initial begin
    int r;
    case (r)
      1: t(1);  // a call in a case item
      default: ;
    endcase
    #1 t(2);  // a call after a delay
  end
endmodule
