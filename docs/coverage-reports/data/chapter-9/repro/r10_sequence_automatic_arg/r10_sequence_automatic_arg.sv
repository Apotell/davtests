module top;
  logic clk, a;
  sequence s(x);
    @(posedge clk) x ##1 a;
  endsequence
  task automatic t;
    logic v;
    @(s(v));
  endtask
  logic w;
  initial @(s(w)) $display("ok");
  sequence s0;
    @(posedge clk) a ##1 a;
  endsequence
  initial @(s0) $display("ok0");
  initial @s0 $display("ok1");
endmodule
// line 8: illegal, an automatic variable as a sequence argument in an event control (9.4.2.4)
// line 11: legal: a static variable as the argument
// lines 15-16: control, legal: a sequence without arguments in an event control
