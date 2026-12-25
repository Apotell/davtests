module top;
  logic clk, a;
  function void f();
    a1: assert property (@(posedge clk) a);
  endfunction
  task t();
    a2: assert property (@(posedge clk) a);
  endtask
endmodule
