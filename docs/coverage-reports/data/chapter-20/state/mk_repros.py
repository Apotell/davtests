import os, subprocess, sys
EV = 'D:/Apotelle/davtests/out/coverage-report'
COV = ['python', 'C:/Users/pmjan/.claude/skills/lrm-coverage-report/scripts/cov.py', '-e', EV]
R = {}
R['r01_simulation_control'] = r'''module top;
  int n = 2;
  initial begin
    $stop;                 // 4 legal
    $stop(0);              // 5 legal
    $finish(n);            // 6 legal: an expression argument
    $exit;                 // 7 legal
    $exit();               // 8 legal: Syntax 20-1 allows empty parentheses
    $stop(1, 2);           // 9 illegal: at most one argument
    $exit(1);              // 10 illegal: $exit takes no argument
    $finish(3);            // 11 illegal (interpretation): the argument is 0, 1 or 2
  end
endmodule
'''
R['r02_time_functions'] = r'''`timescale 10ns / 1ns
module top;
  time t;
  int unsigned s;
  real r;
  initial begin
    t = $time;             // 7 legal
    s = $stime;            // 8 legal
    r = $realtime;         // 9 legal
    t = $time(1);          // 10 illegal: time functions take no argument
    r = $realtime(t);      // 11 illegal: time functions take no argument
  end
endmodule
'''
R['r03_timescale_retrieval'] = r'''timeunit 100ps / 10fs;
module a_dat;
  timeunit 1ms / 1us;
  int u, p;
  initial begin
    u = $timeunit;               // 6 legal: current scope
    p = $timeprecision;          // 7 legal
    u = $timeunit(b_dat.c1);     // 8 legal: a design element
    p = $timeprecision(b_dat.c1);// 9 legal
    u = $timeunit($root);        // 10 legal: simulation time unit
    p = $timeprecision($unit);   // 11 legal: compilation unit
  end
endmodule
module b_dat;
  c_dat c1 ();
endmodule
module c_dat;
endmodule
'''
R['r04_printtimescale_root_unit'] = r'''timeunit 100ps / 10fs;
module top;
  initial begin
    $printtimescale($root);      // 4 legal
    $printtimescale($unit);      // 5 legal
    $printtimescale();           // 6 legal: empty parentheses (the 20.4.2 example)
  end
endmodule
'''
R['r05_printtimescale_args'] = r'''module m;
endmodule
module top;
  int x;
  m m1 ();
  initial begin
    $printtimescale;             // 7 legal: current scope
    $printtimescale(m1);         // 8 legal: an instance
    $printtimescale(top.m1);     // 9 legal: a hierarchical name
    $printtimescale(nosuch);     // 10 illegal: no such design element
    $printtimescale(x);          // 11 illegal (interpretation): a variable is not a design element
    $printtimescale(1);          // 12 illegal: the argument is a hierarchical_identifier
  end
endmodule
'''
R['r06_timeformat_args'] = r'''module top;
  initial begin
    $timeformat;                     // 3 legal: no arguments
    $timeformat(-9, 5, " ns", 10);   // 4 legal
    $timeformat(2, -15, "", 20);     // 5 legal: both ends of the range
    $timeformat(3, 0, "", 20);       // 6 illegal: units_number 3 is out of range
    $timeformat(-9, -16, "", 20);    // 7 illegal: precision_number -16 is out of range
    $timeformat(-9, 5, " ns");       // 8 illegal: Syntax 20-5 needs all four arguments
  end
endmodule
'''
R['r07_conversion_constants'] = r'''module top;
  localparam int I = $rtoi(123.45);                    // 2 legal: constant expression
  localparam real R = $itor(123);                      // 3 legal
  localparam bit [63:0] B = $realtobits(1.5);          // 4 legal
  localparam real BR = $bitstoreal(64'h3FF8000000000000); // 5 legal
  localparam bit [31:0] S = $shortrealtobits(1.5);     // 6 legal
  localparam shortreal SR = $bitstoshortreal(32'h3FC00000); // 7 legal
  localparam logic signed [7:0] SG = $signed(8'hF0);   // 8 legal
  localparam logic [7:0] US = $unsigned(-8'sd16);      // 9 legal
  logic [I-1:0] v;                                     // 10 legal: I used as a constant
  int k;
  initial begin
    k = $rtoi(1.5, 2.5);                               // 13 illegal: one argument
    k = $itor();                                       // 14 illegal: one argument
  end
endmodule
'''
R['r08_typename'] = r'''module top;
  typedef bit node;
  node [2:0] X;
  int signed Y;
  int d[];
  localparam string T1 = $typename(X);            // 6 legal
  localparam string T2 = $typename(logic [3:0]);  // 7 legal: a data type
  localparam string T3 = $typename(top.Y);        // 8 illegal: hierarchical reference in an elaboration-time constant
  localparam string T4 = $typename(d[0]);         // 9 illegal: element of a dynamic object
  string s;
  initial s = $typename(top.Y);                   // 11 legal: not an elaboration-time constant
endmodule
'''
R['r09_bits_rules'] = r'''interface class IC;
endclass
class C implements IC;
endclass
module top;
  typedef struct { logic valid; bit [8:1] data; } MyType;
  typedef int dq_t[$];
  typedef bit [$bits(MyType):1] MyBits;   // 8 legal: elaboration-time constant
  MyBits b;
  int q[$];
  IC ic;
  function automatic dq_t fq();
    return q;
  endfunction
  localparam int PB = $bits(q);           // 15 illegal: q is not a fixed-size type
  int n;
  initial begin
    n = $bits(MyType);                    // 18 legal
    n = $bits(q);                         // 19 legal: 0 when empty
    n = $bits(dq_t);                      // 20 illegal: dynamically sized type identifier
    n = $bits(fq());                      // 21 illegal: function returns a dynamically sized type
    n = $bits(ic);                        // 22 illegal: object of an interface class type
  end
endmodule
'''
R['r10_isunbounded'] = r'''package p;
  parameter int PP = $;
endpackage
module top #(parameter int i = $, parameter int j = 5);
  int v;
  localparam bit U1 = $isunbounded(i);    // 6 legal
  localparam bit U2 = $isunbounded(j);    // 7 legal
  localparam bit U3 = $isunbounded(p::PP);// 8 legal: ps_parameter_identifier
  initial begin
    $display($isunbounded(top.i));        // 10 legal: hierarchical_parameter_identifier
    $display($isunbounded(v));            // 11 illegal: v is not a parameter
    $display($isunbounded(3));            // 12 illegal: not a parameter name
  end
endmodule
'''
R['r11_array_query_rules'] = r'''module top;
  typedef int dq_t[$];
  typedef logic [16:1] Word;
  Word Ram[0:9];
  int a[3][][5];
  int q[$];
  int n;
  localparam int S1 = $size(Word);        // 8 legal: 16
  localparam int S2 = $size(Ram, 2);      // 9 legal: 16
  localparam int S3 = $left(Ram, 1);      // 10 legal: 0
  localparam int S4 = $size(q);           // 11 illegal: type of q is not fixed-size
  localparam int S5 = $size(Ram, n);      // 12 illegal: dimension is not a constant expression
  initial begin
    n = $size(dq_t);                      // 14 illegal: dynamically sized type identifier
    n = $size(a, 2);                      // 15 illegal: dimension 2 is variable-sized (20.7.1)
    n = $size(a, 1);                      // 16 legal
    n = $size(a, 3);                      // 17 legal: fixed-size dimension
    n = $size(a[2], 1);                   // 18 legal
    n = $unpacked_dimensions(a);          // 19 legal
    n = $size(q);                         // 20 legal: a variable, not a type
  end
endmodule
'''
R['r12_math_functions'] = r'''module top;
  localparam int W = $clog2(16);          // 2 legal: constant expression
  localparam int Z = $clog2(0);           // 3 legal: 0
  localparam real S = $sqrt(16.0);        // 4 legal
  localparam real P = $pow(2.0, 3.0);     // 5 legal
  localparam real T = $tanh(0.5);         // 6 legal
  logic [W-1:0] addr;                     // 7 legal: W used as a constant
  real r;
  initial begin
    r = $sin(0.5) + $cos(0.5) + $tan(0.5);      // 10 legal
    r = $asin(0.5) + $acos(0.5) + $atan(0.5);   // 11 legal
    r = $sinh(0.5) + $cosh(0.5);                // 12 legal
    r = $asinh(0.5) + $acosh(1.5) + $atanh(0.5);// 13 legal
    r = $sqrt(1.0, 2.0);                        // 14 illegal: one argument
    r = $pow(2.0);                              // 15 illegal: two arguments
    r = $clog2();                               // 16 illegal: one argument
  end
endmodule
'''
R['r13_bit_vector_rules'] = r'''module top;
  logic [31:0] v;
  real r;
  logic [1:0] bad_bits;
  localparam int C = $countones(8'hF0);   // 5 legal: constant expression
  localparam bit O = $onehot(8'h10);      // 6 legal
  int n;
  initial begin
    n = $countbits(v, bad_bits[0], bad_bits[1]); // 9 legal: variable control bits
    n = $countbits(v, '1, '1);            // 10 legal: repeated control bit
    n = $countbits(r, '1);                // 11 illegal: real is not a bit-stream type
    n = $countones(r);                    // 12 illegal: same rule
    n = $countbits(v);                    // 13 illegal: at least one control bit
    n = $onehot(v, '1);                   // 14 illegal: one argument
  end
endmodule
'''
R['r14_severity_procedural'] = r'''module top;
  int x = 1;
  initial begin
    $fatal;                        // 4 legal
    $fatal(0);                     // 5 legal
    $fatal(1, "x=%0d", x);         // 6 legal
    $error;                        // 7 legal
    $warning("w %0d", x);          // 8 legal
    $info();                       // 9 legal: empty list
    $fatal("no finish number");    // 10 illegal: first argument is a finish_number
    $fatal(3, "bad");              // 11 illegal: finish_number is 0, 1 or 2
  end
endmodule
'''
R['r15_elaboration_severity'] = r'''module test #(N = 1) (input [N-1:0] in, output [N-1:0] out);
  if ((N < 1) || (N > 8))
    $error("Parameter N has an invalid value of %0d", N); // 3 legal: in a generate
  $info("N is %0d", N);                    // 4 legal: outside procedural code
  $warning;                                // 5 legal
  logic v;
  $info("v is %0d", v);                    // 7 illegal: v is not a constant expression
  $fatal(3, "bad finish number");          // 8 illegal: finish_number is 0, 1 or 2
  assign out = in;
endmodule
module top;
  logic [8:0] i, o;
  test #(.N(9)) t (.in(i), .out(o));
endmodule
'''
R['r16_assertion_control'] = r'''module top(input logic clk, a, b);
  a1: assert property (@(posedge clk) a |=> b) $info("assert passed"); else $error("assert failed");
  initial begin
    $assertcontrol(4);                    // 4 legal: Off
    $assertcontrol(3, 15, 7, 0, top.a1);  // 5 legal: On for one assertion
    $assertcontrol(1, , , 0, a1);         // 6 legal: empty optional arguments
    $asserton;                            // 7 legal
    $assertoff(0, top);                   // 8 legal
    $assertkill(0, top.a1);               // 9 legal
    $assertpasson;                        // 10 legal
    $assertpassoff(0);                    // 11 legal
    $assertfailon;                        // 12 legal
    $assertfailoff(0, a1);                // 13 legal
    $assertnonvacuouson;                  // 14 legal
    $assertvacuousoff(0, a1);             // 15 legal
    $assertcontrol;                       // 16 illegal: control_type is required
    $assertcontrol("off");                // 17 illegal: control_type shall be an integer expression
  end
endmodule
'''
R['r17_random_seed'] = r'''module top;
  int seed;
  real rseed;
  logic [3:0] lseed;
  int r;
  initial begin
    r = $random;              // 7 legal
    r = $random(seed);        // 8 legal
    r = $random(lseed);       // 9 legal: integral variable
    r = $random(5);           // 10 illegal: seed shall be an integral variable
    r = $random(rseed);       // 11 illegal: real is not integral
    r = $random(seed + 1);    // 12 illegal: an expression, not a variable
  end
endmodule
'''
R['r18_distribution_args'] = r'''module top;
  integer seed;
  int r;
  initial begin
    r = $dist_uniform(seed, 0, 100);  // 5 legal
    r = $dist_exponential(seed, 0);   // 6 illegal (interpretation): mean shall be greater than 0
    r = $dist_poisson(seed, -1);      // 7 illegal (interpretation): mean shall be greater than 0
    r = $dist_chi_square(seed, 0);    // 8 illegal (interpretation): degree_of_freedom > 0
    r = $dist_t(seed, 0);             // 9 illegal (interpretation): degree_of_freedom > 0
    r = $dist_erlang(seed, 0, 10);    // 10 illegal (interpretation): k_stage > 0
    r = $dist_uniform(seed, 0);       // 11 illegal: three arguments
    r = $dist_normal(seed, 0, 1, 2);  // 12 illegal: three arguments
    r = $dist_exponential(5, 10);     // 13 illegal: seed is an inout argument
  end
endmodule
'''
R['r19_stochastic_queues'] = r'''module top;
  int status, job, inform, value, full;
  initial begin
    $q_initialize(1, 1, 10, status);  // 4 legal
    $q_add(1, 7, 3, status);          // 5 legal
    $q_remove(1, job, inform, status);// 6 legal
    full = $q_full(1, status);        // 7 legal
    $q_exam(1, 2, value, status);     // 8 legal
    $q_initialize(1, 1, 10);          // 9 illegal: four arguments
    $q_exam(1, 2);                    // 10 illegal: four arguments
  end
endmodule
'''
R['r20_pla_tasks'] = r'''module top;
  wire a1, a2, a3;
  wire [1:3] awire;
  logic b1, b2;
  logic [1:2] breg;
  wire w1, w2;
  logic [1:3] mem [1:2];
  logic [3:1] dmem [2:1];
  initial begin
    $async$and$array(mem, {a1, a2, a3}, {b1, b2}); // 10 legal
    $async$nand$plane(mem, awire, breg);           // 11 legal
    $sync$or$array(mem, awire, breg);              // 12 legal
    $sync$nor$plane(mem, awire, breg);             // 13 legal
    $async$and$array(mem, awire, {w1, w2});        // 14 illegal: output terms shall only be variables
    $async$or$array(dmem, awire, breg);            // 15 illegal: memory shall be in ascending order
  end
endmodule
'''
R['r21_system_stacktrace'] = r'''module top;
  int r;
  string trace;
  initial begin
    $system("echo hi");   // 5 legal: as a task
    r = $system("echo");  // 6 legal: as a function
    $system();            // 7 legal: the command is optional
    $stacktrace;          // 8 legal: as a task
    trace = $stacktrace;  // 9 legal: as a function
  end
endmodule
'''
only = sys.argv[1:]
for rid, src in R.items():
    if only and rid not in only:
        continue
    d = f'{EV}/chapter-20/repro/{rid}'
    if not os.path.isdir(d):
        subprocess.run(COV + ['repro', '-c', '20', 'new', rid], check=True, stdout=subprocess.DEVNULL)
    with open(f'{d}/{rid}.sv', 'w', newline='\n') as fh:
        fh.write(src)
print(len(R), 'repros written')
