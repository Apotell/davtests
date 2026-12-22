import os, subprocess, sys
EV = 'D:/Apotelle/davtests/out/coverage-report'
COV = ['python', 'C:/Users/pmjan/.claude/skills/lrm-coverage-report/scripts/cov.py', '-e', EV]
only = sys.argv[1:]
R = {}
R['r01_program_forms'] = r'''package pkg;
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
'''
R['r02_always_in_program'] = r'''module top;
  program p;
    int x;
    always @(x) x = 0;
    initial x = 1;
  endprogram
endmodule
'''
R['r03_primitive_in_program'] = r'''module top;
  wire o, a, b;
  program p;
    and g1 (o, a, b);
    initial ;
  endprogram
endmodule
'''
R['r04_udp_in_program'] = r'''primitive inv (output o, input i);
  table
    0 : 1;
    1 : 0;
  endtable
endprimitive
module top;
  wire o, i;
  program p;
    inv u1 (o, i);
    initial ;
  endprogram
endmodule
'''
R['r05_module_instance_in_program'] = r'''module leaf;
endmodule
module top;
  program p;
    leaf l1 ();
    initial ;
  endprogram
endmodule
'''
R['r06_interface_instance_in_program'] = r'''interface ifc;
  logic s;
endinterface
module top;
  program p;
    ifc i1 ();
    initial ;
  endprogram
endmodule
'''
R['r07_program_instance_in_program'] = r'''program leaf;
  initial ;
endprogram
module top;
  program p;
    leaf l1 ();
    initial ;
  endprogram
endmodule
'''
R['r08_program_decl_in_program'] = r'''module top;
  program p;
    program q;
      initial ;
    endprogram
    initial ;
  endprogram
endmodule
'''
R['r09_module_decl_in_program'] = r'''module top;
  program p;
    module m;
    endmodule
    initial ;
  endprogram
endmodule
'''
R['r10_interface_decl_in_program'] = r'''module top;
  program p;
    interface i;
    endinterface
    initial ;
  endprogram
endmodule
'''
R['r11_generate_always_in_program'] = r'''module top;
  program p;
    int x;
    if (1) begin : g_ok
      initial x = 1;
    end
    if (1) begin : g_bad
      always @(x) x = 0;
    end
  endprogram
endmodule
'''
R['r12_generate_instance_in_program'] = r'''module leaf;
endmodule
module top;
  program p;
    for (genvar i = 0; i < 2; i++) begin : g_ok
      initial ;
    end
    for (genvar j = 0; j < 2; j++) begin : g_bad
      leaf l1 ();
    end
  endprogram
endmodule
'''
R['r13_import_header_program'] = r'''package pkg;
  int pv;
endpackage
program ok1 import pkg::*; (input int a);
endprogram
program ok2 import pkg::*; #(int W = 1) ();
endprogram
program bad import pkg::*;
  initial ;
endprogram
'''
R['r14_import_header_module'] = r'''package pkg;
  int pv;
endpackage
module ok1 import pkg::*; (input int a);
endmodule
module ok2 import pkg::*; #(int W = 1) ();
endmodule
module bad import pkg::*;
  initial ;
endmodule
'''
R['r15_import_header_interface'] = r'''package pkg;
  int pv;
endpackage
interface ok1 import pkg::*; (input int a);
endinterface
interface ok2 import pkg::*; #(int W = 1) ();
endinterface
interface bad import pkg::*;
  logic s;
endinterface
'''
R['r16_timeunits_program'] = r'''program p1;
  timeunit 1ns / 1ps;
  initial ;
  timeunit 1ns / 1ps;
endprogram
program p2;
  timeunit 1ns / 1ps;
  initial ;
  timeunit 1us / 1ns;
endprogram
program p3;
  initial ;
  timeunit 1ns / 1ps;
endprogram
'''
R['r17_timeunits_module_pkg'] = r'''package pk1;
  timeunit 1ns / 1ps;
  timeunit 1ns / 1ps;
endpackage
package pk2;
  timeunit 1ns / 1ps;
  timeunit 1us / 1ns;
endpackage
module m1;
  timeunit 1ns / 1ps;
  timeunit 1ns / 1ps;
endmodule
module m2;
  timeunit 1ns / 1ps;
  timeunit 1us / 1ns;
endmodule
interface i1;
  timeunit 1ns / 1ps;
  timeunit 1us / 1ns;
endinterface
'''
R['r18_program_signal_from_design'] = r'''module top;
  int y;
  program p;
    int x;
    initial x = 1;
  endprogram
  program q;
    int z;
    initial begin
      p.x = 2;
      z = top.y;
    end
  endprogram
  wire w;
  initial begin
    y = p.x;
    p.x = 3;
  end
  assign w = p.x;
endmodule
'''
R['r19_anon_hier_ref'] = r'''module top;
  int y;
  program p;
    int x;
    initial ;
  endprogram
  program q;
    initial p.x = 2;
  endprogram
endmodule
program;
  function int g1();
    return top.y;
  endfunction
  function int g2();
    return top.p.x;
  endfunction
endprogram
'''
R['r20_call_program_sub_from_module'] = r'''module top;
  int v;
  program p;
    task tp();
    endtask
    function int fp();
      return 1;
    endfunction
  endprogram
  task tm();
  endtask
  function int fm();
    return 2;
  endfunction
  program q;
    int a;
    initial begin
      tm();
      a = fm();
      p.tp();
      a = p.fp();
    end
  endprogram
  initial begin
    p.tp();
    v = p.fp();
  end
endmodule
'''
R['r21_call_anon_sub_from_module'] = r'''program;
  task automatic pt();
  endtask
  function automatic int pf();
    return 1;
  endfunction
endprogram
program q;
  initial begin
    int a;
    pt();
    a = pf();
  end
endprogram
module top;
  int v;
  initial begin
    pt();
    v = pf();
  end
endmodule
'''
R['r22_anon_name_clash_package'] = r'''package pkg;
  program;
    function int f();
      return 1;
    endfunction
  endprogram
  int f;
endpackage
'''
R['r23_anon_name_clash_unit'] = r'''program;
  function int f();
    return 1;
  endfunction
endprogram
int f;
'''
R['r24_anon_variable'] = r'''package pkg;
  program;
    int x;
  endprogram
endpackage
'''
R['r25_anon_initial'] = r'''package pkg;
  program;
    initial ;
  endprogram
endpackage
'''
R['r26_anon_interface_class'] = r'''package pkg;
  interface class ic0;
    pure virtual function void f();
  endclass
  program;
    class c;
    endclass
    interface class ic;
      pure virtual function void f();
    endclass
  endprogram
endpackage
'''
R['r29_anon_class_constructor'] = r'''package pkg1;
  class d;
    extern function new();
  endclass
  function d::new();
  endfunction
endpackage
package pkg2;
  program;
    class c;
      extern function new();
    endclass
    function c::new();
    endfunction
  endprogram
endpackage
'''
R['r27_port_connection_example'] = r'''module m;
  logic r;
  wire dw1, dw2;
  initial begin
    r = 0;
    #10 r = 1;
  end
  assign dw1 = r;
  p p_i (dw2, dw1);
  always @(dw2)
    $display("dw2 is %b", dw2);
endmodule
program p (output pw2, input pw1);
  assign pw2 = pw1;
endprogram
'''
R['r28_exit_outside_program'] = r'''module top;
  task automatic tm();
    $exit();
  endtask
  initial begin
    $exit();
    tm();
  end
  program p;
    initial begin
      $exit();
    end
    final $exit();
  endprogram
endmodule
'''
R['r30_program_generate_if'] = r'''module top;
  program p;
    int x;
    if (1) begin : g_if
      initial x = 1;
    end
  endprogram
endmodule
'''
R['r31_program_generate_loop'] = r'''module top;
  program p;
    for (genvar i = 0; i < 2; i++) begin : g_loop
      initial ;
    end
  endprogram
endmodule
'''
R['r32_program_generate_region'] = r'''module top;
  program p;
    int x;
    generate
      initial x = 1;
    endgenerate
  endprogram
endmodule
'''
R['r33_program_severity_task'] = r'''module top;
  $info("module level");
  program p;
    $info("program level");
  endprogram
endmodule
'''
R['r34_module_generate_control'] = r'''module top;
  int x;
  if (1) begin : g_if
    initial x = 1;
  end
  for (genvar i = 0; i < 2; i++) begin : g_loop
    initial ;
  end
  generate
    initial x = 2;
  endgenerate
  $info("module level");
endmodule
'''
for rid, src in R.items():
    if only and rid not in only:
        continue
    d = f'{EV}/chapter-24/repro/{rid}'
    if not os.path.isdir(d):
        subprocess.run(COV + ['repro', '-c', '24', 'new', rid], check=True, stdout=subprocess.DEVNULL)
    with open(f'{d}/{rid}.sv', 'w', newline='\n') as fh:
        fh.write(src)
print(len(R), 'repros written')
