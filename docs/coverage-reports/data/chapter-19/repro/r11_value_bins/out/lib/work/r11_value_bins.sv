module top(input logic clk);
  bit [9:0] v_a;
  real r;
  covergroup cg @(posedge clk);
    coverpoint v_a {
      bins a = { [0:63],65 };               // legal
      bins b[] = { [127:150],[148:191] };   // legal: duplicates kept
      bins c[] = { 200,201,202 };           // legal
      bins d = { [1000:$] };                // legal: $
      bins e[4] = { [300:399] };            // legal: fixed number
      bins others[] = default;              // legal
    }
    rp : coverpoint r {
      bins a1 = { [1.0:3.0] };                       // legal
      bins a2[] = { [1.0:3.0], 7.5 };                // legal
      bins a4 = { [$:0.0] };                         // legal
      bins a5[3] = { [10.0:20.0] };                  // legal
      bins d1 = default;                             // legal
    }
    rq : coverpoint r {
      bins q = { [0.0:1.0] };
      bins d2[] = default;                  // error: real default array
    }
  endgroup
  cg c = new;
endmodule
