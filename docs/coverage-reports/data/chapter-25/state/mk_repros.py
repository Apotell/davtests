import os, re, subprocess, sys
EV = 'D:/Apotelle/davtests/out/coverage-report'
COV = ['python', 'C:/Users/pmjan/.claude/skills/lrm-coverage-report/scripts/cov.py', '-e', EV]
R = {}
R['r01_generate_actual'] = r'''interface bus_if;
  logic s;
  modport mp (input s);
endinterface
module sink (bus_if.mp p);
endmodule
module top;
  bus_if u_ok();
  sink s0 (.p(u_ok));            // 9 legal: control
  if (1) begin : g
    bus_if u_if();
  end
  sink s1 (.p(g.u_if));          // 13 illegal: resolves through a generate block
endmodule
'''
R['r02_extern_dotstar'] = r'''extern interface c5_if(input logic clk, output logic q);
interface c5_if(.*);
  logic r;
endinterface
extern module m5(input logic clk, output logic q);
module m5(.*);
  logic r;
endmodule
module top;
  logic clk, q;
  c5_if u5(.clk(clk), .q(q));
  m5 v5(.clk(clk), .q(q));       // 12 control: the module form
endmodule
'''
R['r03_import_without_ports'] = r'''package p;
  typedef int t;
endpackage
interface b_if import p::*; (input logic c);   // 4 legal: import followed by a port list
endinterface
interface a_if import p::*;                    // 6 illegal: no parameter port list, no port list
  t x;
endinterface
'''
R['r04_timeunit_mismatch'] = r'''interface b_if;
  timeunit 1ns;
  timeprecision 1ps;
  logic x;
  timeunit 1ns;                  // 5 legal: repeats and matches
endinterface
interface a_if;
  timeunit 1ns;
  logic x;
  timeunit 1us;                  // 10 illegal: does not match the previous timeunit
endinterface
'''
R['r05_size_form_range'] = r'''interface bus_if;
  logic v;
endinterface
module top;
  logic w [4];                   // 6 size form, variable
  logic x [0:3];                 // 7 control
  bus_if arr [4]();              // 8 size form, instance array
  bus_if arr2 [0:3]();           // 9 control
  virtual bus_if vifs [2];       // 10 size form, virtual interface array
  virtual bus_if vifs2 [0:1];    // 11 control
endmodule
'''
R['r06_duplicate_ansi_port'] = r'''interface e1_if(input logic a, input logic a);       // 1 illegal: port a defined twice
endinterface
module m1(input logic a, input logic a);             // 3 illegal: the same in a module (control)
endmodule
interface e2_if(input logic b, output logic b);      // 5 illegal: port b defined twice
endinterface
'''
R['r07_generic_port_typedef'] = r'''interface ebus_i;
  typedef enum {Y, N} choice;
  choice Q;
  localparam True = 1;
  modport mp (input Q);
endinterface
module sub_g (interface.mp i);
  typedef i.choice yes_no;       // 9 legal, through the generic port
  int t;
  initial t = i.True;            // 11 legal
endmodule
module sub_n (ebus_i.mp i);
  typedef i.choice yes_no;       // 15 control: the named port
  int t;
  initial t = i.True;            // 17 control
endmodule
module Top;
  ebus_i ebus();
  sub_g s1(ebus.mp);
  sub_n s2(ebus.mp);
endmodule
'''
R['r08_generic_port_calls'] = r'''interface simple_bus;
  function int inc(int x);
    return x + 1;
  endfunction
  task targetRead;
  endtask
endinterface
module g_mod (interface a);
  int r;
  initial a.targetRead;          // 11 legal, through the generic port
  assign r = a.inc(4);           // 12 legal
endmodule
module n_mod (simple_bus a);
  int r;
  initial a.targetRead;          // 16 control: the named port
  assign r = a.inc(4);           // 17 control
endmodule
module top;
  simple_bus sb();
  g_mod g(sb);
  n_mod n(sb);
endmodule
'''
R['r09_hier_task_not_exported'] = r'''interface simple_bus;
  logic req;
  modport target (input req);
endinterface
module memMod (simple_bus.target a);
  task a.Read;                   // 7 illegal: not extern in the interface, not exported
  endtask
endmodule
interface good_bus;
  extern task Read;
  modport target (export Read);
endinterface
module goodMod (good_bus.target a);
  task a.Read;                   // 16 control: exported by the modport
  endtask
endmodule
module top;
  simple_bus sb();
  memMod mem(sb);
  good_bus gb();
  goodMod gm(gb);
endmodule
'''
R['r10_export_elaboration_errors'] = r'''interface bus1;
  modport target (export Read);
endinterface
module mod1 (bus1.target a);     // 5 does not define Read (25.7: elaboration error)
endmodule
interface bus2;
  modport target (export task Read(input logic [7:0] raddr));
endinterface
module mod2 (bus2.target a);
  task a.Read(input int raddr);  // 12 does not match the export prototype (25.7: elaboration error)
  endtask
endmodule
module top;
  bus1 b1();
  mod1 m1(b1);
  bus2 b2();
  mod2 m2(b2);
endmodule
'''
R['r11_forkjoin_prototype_mismatch'] = r'''interface simple_bus;
  extern forkjoin task Read(input logic [7:0] raddr);
  modport target (export Read);
endinterface
module badMod (simple_bus.target a);
  task a.Read(input string raddr);       // 7 illegal: argument type differs from the prototype
  endtask
endmodule
module goodMod (simple_bus.target a);
  task a.Read(input logic [7:0] raddr);  // 11 control: same type
  endtask
endmodule
module top;
  simple_bus sb();
  badMod b1(sb);
  goodMod g1(sb);
endmodule
'''
R['r12_disable_via_interface'] = r'''interface simple_bus;
  extern forkjoin task Read(input logic [7:0] raddr);
  modport target (export Read);
endinterface
module memMod (simple_bus.target a);
  task a.Read(input logic [7:0] raddr);
  endtask
endmodule
module top;
  simple_bus sb_intf();
  memMod mem1(sb_intf);
  memMod mem2(sb_intf);
  initial disable sb_intf.Read;  // 14 legal (25.7.4): disables all calls of the task
endmodule
'''
R['r13_disable_via_module'] = r'''interface simple_bus;
  extern forkjoin task Read(input logic [7:0] raddr);
  modport target (export Read);
endinterface
module memMod (simple_bus.target a);
  task a.Read(input logic [7:0] raddr);
  endtask
  task plain;
  endtask
endmodule
module top;
  simple_bus sb_intf();
  memMod mem1(sb_intf);
  memMod mem2(sb_intf);
  initial disable mem1.plain;    // 16 control: a task declared by name in the module
  initial disable mem1.a.Read;   // 17 legal (25.7.4): only that instance's task call
endmodule
'''
R['r14_multiple_export_elaboration'] = r'''interface simple_bus;
  extern task Ping(input int v);
  extern function int Get();
  modport target (export Ping, Get);
endinterface
module pingMod (simple_bus.target a);
  task a.Ping(input int v);
  endtask
  function int a.Get();
    return 1;
  endfunction
endmodule
module top;
  simple_bus sb();
  pingMod p1(sb);                // 14 first exporter
  pingMod p2(sb);                // 15 second exporter of Ping (task without forkjoin) and of Get (function)
endmodule
'''
R['r15_parameter_overrides'] = r'''interface lp_if #(parameter int N = 4);
  localparam W = 8;
endinterface
module mm #(parameter int N = 4);
  localparam W = 8;
endmodule
module top;
  lp_if #(.N(2)) u1();           // 1 control: a parameter
  lp_if #(.W(8)) u2();           // 1 illegal: W is a localparam
  lp_if #(.WIDTH(16)) u3();      // 1 illegal: no parameter WIDTH
  mm #(.N(2)) m1();              // 1 control
  mm #(.W(8)) m2();              // 1 illegal: localparam of a module (control)
  mm #(.WIDTH(16)) m3();         // 1 illegal: no parameter WIDTH on a module (control)
endmodule
'''
R['r16_param_prototype_width'] = r'''interface lit_bus;
  modport initiator (import task Read(input logic [7:0] raddr));
  task Read(input logic [3:0] raddr);  // 3 illegal: literal prototype [7:0] (control: reported)
  endtask
endinterface
interface par_bus #(AWIDTH = 8);
  modport initiator (import task Read(input logic [AWIDTH-1:0] raddr));
  task Read(input logic [3:0] raddr);  // 8 illegal: AWIDTH is 8, so the prototype is [7:0]
  endtask
endinterface
module top;
  lit_bus lb();
  par_bus pb();
endmodule
'''
R['r17_virtual_cont_assign'] = r'''interface SBus;
  logic req;
endinterface
module top;
  SBus s();
  virtual SBus v = s;
  logic r, r2;
  initial r2 = v.req;            // 7 legal: procedural use
  assign r = v.req;              // 8 illegal: continuous assignment
endmodule
'''
R['r18_virtual_relational'] = r'''interface SBus;
  logic req;
endinterface
module top;
  virtual SBus v1, v2;
  bit b;
  initial begin
    b = (v1 == v2);              // 7 legal
    b = (v1 != v2);              // 8 legal
    b = (v1 < v2);               // 9 illegal: only =, == and != are allowed
  end
endmodule
'''
R['r19_virtual_hier_ref'] = r'''interface h_if;
  logic a;
  assign a = top.ext;            // 3 hierarchical reference to an object outside the interface
endinterface
interface ok_if;
  logic a;
endinterface
module top;
  logic ext;
  virtual ok_if v1;              // 10 control
  virtual h_if v4;               // 11 illegal: h_if holds a hierarchical reference
endmodule
'''
R['r20_virtual_param_mismatch'] = r'''interface pi #(int W = 8);
  logic [W-1:0] d;
endinterface
module top;
  pi #(16) p16();
  pi #(32) p32();
  virtual pi #(16) v16;
  virtual pi #(32) v32;
  initial begin
    v16 = p16;                   // 10 legal: same parameter values
    v16 = p32;                   // 11 illegal: parameter values do not match
    v16 = v32;                   // 12 illegal: parameter values do not match
  end
endmodule
'''
R['r21_unresolved_hier_member'] = r'''interface ebus_i;
  integer I;
endinterface
module sub;
  integer k;
endmodule
module Top;
  ebus_i ebus();
  sub s1();
  initial begin
    Top.ebus.I = 0;              // 11 control: a member of the interface
    Top.ebus.J = 0;              // 12 illegal: the interface declares no J
    Top.s1.k = 0;                // 13 control: a member of the module
    Top.s1.zz = 0;               // 14 illegal: the module declares no zz (control: reported?)
  end
endmodule
'''
R['r22_modport_hides_generic'] = r'''interface ebus_i;
  integer I;
  logic Q;
  modport mp (input Q);
endinterface
module sub_g (interface.mp i);
  initial i.I = 0;               // 8 illegal: I is not listed in mp
endmodule
module sub_n (ebus_i.mp i);
  initial i.I = 0;               // 11 control: reported through the named port
endmodule
module Top;
  ebus_i ebus();
  sub_g s1(ebus.mp);
  sub_n s2(ebus.mp);
endmodule
'''
R['r23_specify_input_destination'] = r'''interface itf;
  logic c, d;
  modport mp (input c, d);
endinterface
module m (itf.mp ch);
  specify
    (ch.c => ch.d) = 3;          // 8 illegal: d is an input terminal
  endspecify
endmodule
module m2 (input c, input d);
  specify
    (c => d) = 3;                // 13 illegal: the same in a module (control)
  endspecify
endmodule
'''
R['r24_specify_ref_terminal'] = r'''interface itf;
  logic c, q, r;
  modport mp (input c, output q, ref r);
endinterface
module m (itf.mp ch);
  specify
    (ch.r => ch.q) = 3;          // 8 illegal: ref terminal of a modport
  endspecify
endmodule
module m2 (input c, output q, ref logic r);
  specify
    (r => q) = 3;                // 13 illegal: ref port of a module
  endspecify
endmodule
'''
R['r25_prototype_formal_names'] = r'''interface simple_bus;
  modport initiator (import task Read(input logic [7:0] raddr));
  task Read(input logic [7:0] addr);   // 3 illegal: formal name differs from the prototype
  endtask
endinterface
interface good_bus;
  modport initiator (import task Read(input logic [7:0] raddr));
  task Read(input logic [7:0] raddr);  // 8 control: same name
  endtask
endinterface
module top;
  simple_bus sb();
  good_bus gb();
endmodule
'''
R['r26_modport_at_instance'] = r'''interface simple_bus;
  modport target (import targetRead);
  task targetRead;
  endtask
  task initiatorRead;
  endtask
endinterface
module memMod (simple_bus a);
  initial a.initiatorRead;       // 10 not imported by the modport that the instance selects
endmodule
module top;
  simple_bus sb_intf();
  memMod mem(sb_intf.target);    // 15 selects the modport target
endmodule
'''
R['r27_virtual_in_port_item_union'] = r'''interface bus_if;
  logic s;
endinterface
module m (virtual bus_if vp);          // 5 illegal: virtual interface as a port
endmodule
interface holder;
  virtual bus_if vi;                   // 9 illegal: virtual interface as an interface item
endinterface
module top;
  union { virtual bus_if v; int i; } u;  // 13 illegal: member of a union
endmodule
'''
R['r28_assertion_label'] = r'''interface bus_if (input logic clk);
  logic req, gnt;
  property p_req_gnt;
    @(posedge clk) req |-> ##[1:3] gnt;
  endproperty
  a_req_gnt : assert property (p_req_gnt);   // 6 labelled concurrent assertion
endinterface
module top;
  logic clk;
  bus_if b(clk);
endmodule
'''
R['r29_modport_typespec'] = r'''interface bus_if #(parameter int W = 8);
  logic [W-1:0] data, result;
  modport target (input data, output result);
endinterface
module proc (bus_if.target b);   // 5 the port type names the modport target of bus_if
endmodule
module top;
  bus_if #(16) b16();
  proc u1(.b(b16));
endmodule
'''
if __name__ == '__main__':
    for k, v in R.items():
        d = EV + '/chapter-25/repro/' + k
        if not os.path.isdir(d):
            subprocess.run(COV + ['repro', '-c', '25', 'new', k], check=True, capture_output=True)
        v = '\n'.join(re.sub(r'// \d+ ', '// %d ' % (i + 1), l) for i, l in enumerate(v.split('\n')))
        open(d + '/' + k + '.sv', 'w', encoding='ascii', newline='\n').write(v)
    print(len(R))
