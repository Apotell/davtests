package pkg;
  int pv;
endpackage
interface ifc;
  logic s;
  program pi;
    initial ;
  endprogram
endinterface
module top;
  logic clk;
  int shared;
  program p1;
    int x;
    class c;
      int id;
    endclass
    function int f();
      return 1;
    endfunction
    task t();
    endtask
    c obj = new;
    assert property (@(posedge clk) x == 1);
    initial x = f();
    final x = 0;
  endprogram : p1
  program automatic p2 (input clk, input [16:1] addr, inout [7:0] data);
    initial ;
  endprogram
  program p3 (interface device_ifc);
    initial ;
  endprogram
  program p4 (a, b);
    input a;
    output b;
    assign b = a;
  endprogram
  program p5 (.*);
    initial ;
  endprogram
  (* attr *) program p6 import pkg::*; (input int a);
    initial ;
  endprogram
  extern program p7 (input int a);
endmodule
