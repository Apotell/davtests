module top(input logic clk);
  int a;
  task t;
    a = a + 1;
  endtask
  function void f();
  endfunction
  covergroup cg1 @@(begin t);              // legal
    coverpoint a;
  endgroup
  covergroup cg2 @@(end f or begin t);     // legal
    coverpoint a;
  endgroup
  covergroup cg3 @(posedge clk);
    type_option.strobe = 1;                // legal
    coverpoint a;
  endgroup
  covergroup cg4 with function sample(int s);   // legal
    coverpoint s;
  endgroup
  covergroup cg5 @@(begin nosuch);         // control: no task nosuch
    coverpoint a;
  endgroup
  cg1 c1 = new;
  cg2 c2 = new;
  cg3 c3 = new;
  cg4 c4 = new;
  cg5 c5 = new;
  initial c4.sample(a);
endmodule
