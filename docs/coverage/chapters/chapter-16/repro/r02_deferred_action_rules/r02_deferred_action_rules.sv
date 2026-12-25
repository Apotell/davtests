module top;
  logic a, b;
  int s;
  task t(); endtask
  function int f(); return 1; endfunction
  task automatic tr(ref int x); endtask
  always_comb begin
    a1: assert #0 (a) else begin $error("x"); end
    a2: assert #0 (a) b = 1'b0;
    a3: assert final (a) else f();
    a4: assert #0 (a) tr(s);
    a5: assert #0 (a) t(); else $error("fail");
  end
  initial begin
    automatic int k = 0;
    a6: assert #0 (a) tr(k);
  end
endmodule
