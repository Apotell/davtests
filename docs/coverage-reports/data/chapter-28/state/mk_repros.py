import os, subprocess, sys
EV = 'D:/Apotelle/davtests/out/coverage-report'
COV = ['python', 'C:/Users/pmjan/.claude/skills/lrm-coverage-report/scripts/cov.py', '-e', EV]
R = {}
R['r01_gate_keywords'] = r'''module top;
  wire o, o1, o2, a, b, c, d, n, p;
  and g_and (o, a, b);
  nand g_nand (o, a, b, c);
  nor g_nor (o, a, b);
  or g_or (o, a, b);
  xor g_xor (o, a, b);
  xnor g_xnor (o, a, b);
  buf g_buf (o, a);
  not g_not (o1, o2, a);
  bufif0 g_bufif0 (o, a, c);
  bufif1 g_bufif1 (o, a, c);
  notif0 g_notif0 (o, a, c);
  notif1 g_notif1 (o, a, c);
  nmos g_nmos (o, a, c);
  pmos g_pmos (o, a, c);
  rnmos g_rnmos (o, a, c);
  rpmos g_rpmos (o, a, c);
  cmos g_cmos (o, a, n, p);
  rcmos g_rcmos (o, a, n, p);
  tran g_tran (a, b);
  rtran g_rtran (a, b);
  tranif0 g_tranif0 (a, b, c);
  tranif1 g_tranif1 (a, b, c);
  rtranif0 g_rtranif0 (a, b, c);
  rtranif1 g_rtranif1 (a, b, c);
  pullup g_pullup (o);
  pulldown g_pulldown (o);
  and (o, a);
  nand n1 (o, a, b), n2 (o1, a, b);
endmodule
'''
R['r02_strength_legal'] = r'''module top;
  wire o, a, b, c;
  and (strong0, strong1) g1 (o, a, b);
  and (strong1, strong0) g2 (o, a, b);
  nor (highz1, strong0) g3 (o, a, b);
  or (pull1, highz0) g4 (o, a, b);
  bufif1 (weak0, supply1) g5 (o, a, c);
  notif0 (supply0, weak1) #(1, 2, 3) g6 (o, a, c);
  nand (strong0, pull1) #2 g7 (o, a, b), g8 (o, a, c);
  pullup g9 (o);
  pullup (strong1) g10 (o);
  pullup (strong0, pull1) g11 (o);
  pulldown (pull0) g12 (o);
  pulldown (pull0, strong1) g13 (o);
endmodule
'''
R['r03_strength_one_value'] = r'''module top;
  wire o, a, b;
  and (strong0) g1 (o, a, b);
endmodule
'''
R['r04_strength_highz0_highz1'] = r'''module top;
  wire o, a, b;
  and (highz0, highz1) g1 (o, a, b);
endmodule
'''
R['r05_strength_highz1_highz0'] = r'''module top;
  wire o, a, b;
  or (highz1, highz0) g2 (o, a, b);
endmodule
'''
R['r06_strength_after_delay'] = r'''module top;
  wire o, a, b;
  and #1 (strong0, strong1) g1 (o, a, b);
endmodule
'''
R['r07_strength_nmos'] = r'''module top;
  wire o, a, c;
  nmos (strong0, strong1) g1 (o, a, c);
endmodule
'''
R['r08_strength_cmos'] = r'''module top;
  wire o, a, n, p;
  cmos (strong0, strong1) g3 (o, a, n, p);
endmodule
'''
R['r09_strength_tran'] = r'''module top;
  wire a, b;
  tran (strong0, strong1) g4 (a, b);
endmodule
'''
R['r10_strength_tranif'] = r'''module top;
  wire a, b, c;
  tranif1 (strong0, strong1) g5 (a, b, c);
endmodule
'''
R['r11_strength_same_side'] = r'''module top;
  wire o, a, b;
  and (strong0, weak0) g1 (o, a, b);
  and (strong1, supply1) g2 (o, a, b);
endmodule
'''
R['r12_pull_strength_wrong_side'] = r'''module top;
  wire o;
  pullup (strong0) g1 (o);
  pulldown (strong1) g2 (o);
  pullup (highz1) g3 (o);
endmodule
'''
R['r13_delay_counts'] = r'''module top;
  wire o, o1, a, b, c, n, p;
  and #1 g1 (o, a, b);
  and #(1, 2) g2 (o, a, b);
  and #(1:2:3, 4:5:6) g3 (o, a, b);
  buf #(1, 2) g4 (o, a);
  bufif1 #(1, 2, 3) g5 (o, a, c);
  nmos #(1, 2, 3) g6 (o, a, c);
  cmos #(1, 2, 3) g7 (o, a, n, p);
  tranif1 #(1, 2) g8 (a, b, c);
  and #0 g9 (o, a, b);
endmodule
'''
R['r14_delay_and_three'] = r'''module top;
  wire o, a, b;
  and #(1, 2, 3) g1 (o, a, b);
endmodule
'''
R['r15_delay_buf_three'] = r'''module top;
  wire o, a;
  buf #(1, 2, 3) g1 (o, a);
endmodule
'''
R['r16_delay_enable_four'] = r'''module top;
  wire o, a, c;
  bufif1 #(1, 2, 3, 4) g1 (o, a, c);
endmodule
'''
R['r17_delay_mos_four'] = r'''module top;
  wire o, a, c;
  nmos #(1, 2, 3, 4) g1 (o, a, c);
endmodule
'''
R['r18_delay_tranif_three'] = r'''module top;
  wire a, b, c;
  tranif1 #(1, 2, 3) g1 (a, b, c);
endmodule
'''
R['r19_delay_tran'] = r'''module top;
  wire a, b;
  tran #1 g1 (a, b);
endmodule
'''
R['r20_delay_pull'] = r'''module top;
  wire o;
  pullup #1 g1 (o);
  pulldown #(1, 2) g2 (o);
endmodule
'''
R['r21_array_legal'] = r'''module leaf (input [1:0] p);
endmodule
module top;
  wire [3:0] o, a, b;
  wire o1, a1, b1;
  wire [7:0] w8;
  and g1 [3:0] (o, a, b);
  and g2 [0:3] (o, a, b);
  and g3 [2:2] (o1, a1, b1);
  and g5 [3:0] (o1, a1, b1);
  nand #2 x1 [0:1] (o[1:0], a[1:0], b[1:0]), y1 [2:3] (o[3:2], a[3:2], b[3:2]);
  leaf l1 [3:0] (w8);
  and u1 (o1, a1, b1), (o1, a1, b1);
endmodule
'''
R['r22_array_param_range'] = r'''module top;
  parameter N = 3;
  localparam M = 1;
  wire [3:0] o, a, b;
  wire [1:0] p, q, r;
  and g1 [3:0] (o, a, b);
  and g2 [N:0] (o, a, b);
  and g3 [M:0] (p, q, r);
  and g4 [1+2:0] (o, a, b);
endmodule
'''
R['r23_array_dup_name'] = r'''module top;
  wire [3:0] o, a, b;
  wire [3:0] o2, a2, b2;
  nand #2 x_nand[0:3] (o, a, b), y_nand[4:7] (o2, a2, b2);
  nand #2 t_nand[0:3] (o, a, b), t_nand[4:7] (o2, a2, b2);
endmodule
'''
R['r24_array_var_range'] = r'''module top;
  int n = 3;
  wire [3:0] o, a, b;
  and g1 [n:0] (o, a, b);
endmodule
'''
R['r25_array_unnamed'] = r'''module top;
  wire [3:0] o, a, b;
  and [3:0] (o, a, b);
endmodule
'''
R['r26_array_widths'] = r'''module leaf (input [1:0] p);
endmodule
module leaf2 (input [1:0] p, input q);
endmodule
module top;
  wire [8:0] w9;
  wire [7:0] o8, w8;
  wire [3:0] a4, b4;
  wire [2:0] w3;
  wire [6:0] w7;
  and g1 [3:0] (o8, a4, b4);
  and g2 [3:0] (a4, w3, b4);
  and g3 [3:0] (a4, a4, w3);
  and g4 [1:0] (a4, a4, b4);
  and g5 [3:0] (a4, a4, b4);
  leaf l1 [3:0] (w8);
  leaf l2 [3:0] (w7);
  leaf l3 [3:0] (w9);
  leaf2 l4 [3:0] (w8, w3);
endmodule
'''
R['r27_terms_bad'] = r'''module top;
  wire o, a, b, c, n;
  and (o);
  not (a);
  bufif1 (o, a);
  nmos (o, a);
  cmos (o, a, n);
  tran (a, b, c);
  tranif1 (a, b);
  pullup (a, b);
  and ();
endmodule
'''
R['r28_terms_nonlvalue'] = r'''module top;
  wire a, b, c, d;
  and (1'b0, a, b);
  not (a + b, c);
  tran (1'b0, a);
  bufif1 (a & b, c, d);
  buf (c, a);
endmodule
'''
R['r29_terminal_directions'] = r'''module top;
  wire o, o1, o2, o3, a, b, c;
  not g1 (o1, o2, a);
  buf g2 (o1, o2, o3, a);
  tran g3 (a, b);
  rtranif1 g4 (a, b, c);
  not g5 (o1, a);
  bufif1 g6 (o, a, c);
endmodule
'''
R['r30_rtran_rules'] = r'''module top;
  wire [3:0] v, w;
  wire s, t, c;
  real r;
  logic l;
  bit bt;
  rtran g1 (s, t);
  rtran g2 (v[0], w[1]);
  rtranif1 g3 (s, t, c);
  rtranif0 g4 (v[1], w[2], l);
  tranif1 g5 (s, t, bt);
  tran g6 (v, w);
  rtran g7 (v, w);
  rtranif1 g8 (v, w, c);
  rtranif0 g9 (v, s, c);
  tranif1 g10 (s, t, r);
endmodule
'''
R['r31_tran_nettypes'] = r'''module top;
  nettype logic nt1;
  nettype logic nt2;
  nt1 a1, b1;
  nt2 a2;
  wire w;
  tran g1 (a1, b1);
  tran g2 (a1, a2);
  tran g3 (a1, w);
  rtran g4 (a1, b1);
endmodule
'''
R['r32_trireg_legal'] = r'''module top;
  trireg (large) #(0, 0, 50) cap1;
  trireg (small) cap2;
  trireg (medium) #(1, 2) cap3;
  trireg cap4;
  wire a, c;
  nmos n1 (cap1, a, c);
endmodule
'''
R['r33_trireg_huge'] = r'''module top;
  trireg (huge) t;
endmodule
'''
R['r34_trireg_four_delays'] = r'''module top;
  trireg #(1, 2, 3, 4) t;
endmodule
'''
R['r35_wire_charge_strength'] = r'''module top;
  wire (large) w;
endmodule
'''
R['r36_net_delays_strengths'] = r'''module top;
  wire #(1, 2, 3) w1;
  wire #(1:2:3, 4:5:6, 7:8:9) w2;
  wire #5 w3;
  tri0 t0;
  tri1 t1;
  supply0 s0;
  supply1 s1;
  wire (strong0, pull1) w4 = 1'b1;
  assign #(1, 2, 3) w1 = 1'b1;
  assign (weak0, weak1) w3 = 1'b0;
endmodule
'''
R['r37_net_delay_four'] = r'''module top;
  wire #(1, 2, 3, 4) w;
endmodule
'''
R['r38_assign_highz0_highz1'] = r'''module top;
  wire w;
  assign (highz0, highz1) w = 1'b1;
endmodule
'''
R['r39_assign_highz1_highz0'] = r'''module top;
  wire w;
  assign (highz1, highz0) w = 1'b1;
endmodule
'''
R['r40_net_decl_highz1_highz0'] = r'''module top;
  wire (highz1, highz0) w2 = 1'b1;
endmodule
'''
R['r41_net_decl_highz0_highz1'] = r'''module top;
  wire (highz0, highz1) w2 = 1'b1;
endmodule
'''
R['r42_delay_mtm'] = r'''module top;
  parameter min_hi = 97, typ_hi = 100, max_hi = 107;
  wire io1, io2, dir, o, a;
  bufif0 #(5:7:9, 8:10:12, 15:18:21) b1 (io1, io2, dir);
  bufif1 #(6:8:10, 5:7:9, 13:17:19) b2 (io2, io1, dir);
  and #(9:7:5) g1 (o, a, a);
  or #(min_hi:typ_hi:max_hi, 1) g2 (o, a, a);
endmodule
'''
R['r43_trireg_missing_rise'] = r'''module top;
  trireg (large) #(,,50) t;
endmodule
'''
R['r44_lrm_examples'] = r'''module DFF (output q, input d, input clk);
endmodule
module driver (in, out, en);
  input [3:0] in;
  output [3:0] out;
  input en;
  bufif0 ar[3:0] (out, in, en);
endmodule
module busdriver (busin, bushigh, buslow, enh, enl);
  input [15:0] busin;
  output [7:0] bushigh, buslow;
  input enh, enl;
  driver busar3 (busin[15:12], bushigh[7:4], enh);
  driver busar2 (busin[11:8], bushigh[3:0], enh);
  driver busar1 (busin[7:4], buslow[7:4], enl);
  driver busar0 (busin[3:0], buslow[3:0], enl);
endmodule
module busdriver_equiv (busin, bushigh, buslow, enh, enl);
  input [15:0] busin;
  output [7:0] bushigh, buslow;
  input enh, enl;
  driver busar[3:0] (.out({bushigh, buslow}), .in(busin),
                     .en({enh, enh, enl, enl}));
endmodule
module dffn (q, d, clk);
  parameter bits = 1;
  input [bits-1:0] d;
  output [bits-1:0] q;
  input clk;
  DFF dff[bits-1:0] (q, d, clk);
endmodule
module MxN_pipeline (in, out, clk);
  parameter M = 3, N = 4;
  input [M-1:0] in;
  output [M-1:0] out;
  input clk;
  wire [M*(N-1):1] t;
  dffn #(M) p[1:N] ({out, t}, {t, in}, clk);
endmodule
module top;
  wire [15:0] bi;
  wire [7:0] bh, bl;
  wire eh, el, clk;
  wire [2:0] i3, o3;
  busdriver bd (bi, bh, bl, eh, el);
  busdriver_equiv be (bi, bh, bl, eh, el);
  MxN_pipeline pl (i3, o3, clk);
endmodule
'''
R['r45_empty_terminal_list'] = r'''module top;
  and ();
endmodule
'''
only = sys.argv[1:]
for rid, src in R.items():
    if only and rid not in only:
        continue
    d = f'{EV}/chapter-28/repro/{rid}'
    if not os.path.isdir(d):
        subprocess.run(COV + ['repro', '-c', '28', 'new', rid], check=True, stdout=subprocess.DEVNULL)
    with open(f'{d}/{rid}.sv', 'w', newline='\n') as fh:
        fh.write(src)
print(len(R), 'repros written')
