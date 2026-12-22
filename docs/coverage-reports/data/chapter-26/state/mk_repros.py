import os, subprocess, sys
EV = 'D:/Apotelle/davtests/out/coverage-report'
COV = ['python', 'C:/Users/pmjan/.claude/skills/lrm-coverage-report/scripts/cov.py', '-e', EV]
R = {}
R['r01_cu_ref'] = r'''int g = 5;
package p;
  int ok = 1;
  int x = g;             // 4 illegal: refers to a compilation-unit item
  int y = ok;            // 5 legal: an item of the package
  function int f();
    return g;            // 7 illegal: refers to a compilation-unit item
  endfunction
endpackage
'''
R['r02_pkg_hier_ref'] = r'''module top;
  int s;
endmodule
package p;
  int own;
  function int f();
    return own;          // 7 legal: created within the package
  endfunction
  function int h();
    return top.s;        // 10 illegal: hierarchical reference out of the package
  endfunction
endpackage
'''
R['r03_pkg_net_assign'] = r'''package p;
  wire v;                // 2 legal: a net without an assignment
  wire w = 1'b1;         // 3 illegal: net declaration assignment
  wire [3:0] u = 4'hf;   // 4 illegal: net declaration assignment
endpackage
'''
R['r08_import_local_conflict'] = r'''package q;
  const int c = 0;
endpackage
module m1;
  int c;                 // 5 local declaration
  import q::c;           // 6 illegal: explicit import of a name declared in the scope
endmodule
module m2;
  import q::c;           // 9 explicit import
  int c;                 // 10 illegal: declared after the explicit import
endmodule
module m3 import q::c; (input int a);
  int c;                 // 13 illegal: header import, then a declaration
endmodule
module m4;
  import q::*;
  int c;                 // 17 legal: a wildcard import does not conflict with a declaration
endmodule
'''
R['r09_import_two_pkgs'] = r'''package p;
  const int c = 1;
endpackage
package q;
  const int c = 0;
endpackage
module m1;
  import p::c;           // 8 explicit import
  import q::c;           // 9 illegal: the same identifier from another package
endmodule
module m2;
  import p::c;           // 12 legal: the same identifier from the same package twice
  import p::c;
endmodule
'''
R['r10_wildcard_late_decl'] = r'''package p;
  int x;
  int y;
endpackage
module top;
  import p::*;
  if (1) begin : b
    initial x = 1;       // 8 makes p::x locally visible in top
  end
  int x;                 // 11 illegal: declared after p::x became locally visible
  int z = y;             // 12 makes p::y locally visible in top
  int y;                 // 13 illegal: declared after p::y became locally visible
endmodule
'''
R['r11_wildcard_ambiguous'] = r'''package p;
  const int c = 1;
endpackage
package q;
  const int c = 0;
endpackage
module m;
  import p::*;
  import q::*;
  int a = p::c;          // 10 legal: qualified
  int b = c;             // 11 illegal: both wildcard imports define c
endmodule
'''
R['r12_compile_order'] = r'''module m;
  import p::*;           // 2 package p follows this module
  int a = x;
endmodule
package p;
  int x;
endpackage
'''
R['r15_body_import_after_ports'] = r'''package p;
  typedef logic [7:0] byte_t;
endpackage
module m1 (input byte_t d);   // 4 byte_t is not visible yet
  import p::*;
endmodule
module m2 import p::*; (input byte_t d);   // 7 legal: header import
endmodule
'''
R['r16_explicit_after_wildcard_ref'] = r'''package p;
  const int c = 1;
endpackage
package q;
  const int c = 0;
endpackage
module m1;
  import q::*;
  wire a = c;            // 9 imports q::c
  import p::c;           // 10 illegal: conflicts with q::c
endmodule
module m2;
  import q::*;
  import p::c;           // 14 legal: no reference came first
  wire a = c;
endmodule
'''
R['r17_export_not_candidate'] = r'''package p1;
  int x;
endpackage
package p2;
  import p1::*;
  export p1::x;          // 7 legal
  export p1::z;          // 8 illegal: p1 declares no z
endpackage
'''
R['r18_export_other_package'] = r'''package p1;
  int x;
endpackage
package p7;
  int x;
endpackage
package p2;
  import p1::x;
  export p1::x;          // 10 legal
  export p7::x;          // 11 illegal: not imported from p7
endpackage
'''
R['r19_export_decl_after'] = r'''package p1;
  int x, y;
endpackage
package p6;
  import p1::*;
  export p1::x;          // 7 counts as a reference to x
  int x;                 // 8 illegal
endpackage
package p9;
  import p1::*;
  int y;                 // 12 legal: no reference to y first
endpackage
'''
R['r20_export_unreferenced_wildcard'] = r'''package p1;
  int x, y;
endpackage
package p3;
  import p1::*;
  export p1::*;
  int q = x;             // 8 references x only
endpackage
package p8;
  import p1::*;
  export *::*;
endpackage
module m;
  import p3::*;
  int a = x;             // 16 legal: x was referenced in p3
  int b = y;             // 17 illegal: y was never imported into p3
endmodule
module n;
  import p8::*;
  int c = x;             // 21 illegal: p8 references nothing
endmodule
'''
R['r21_export_assertion_items'] = r'''package p1;
  property pr(a);
    a;
  endproperty
  sequence sq(a);
    a;
  endsequence
  let le(a) = a + 1;
endpackage
package p2;
  import p1::*;
  export p1::*;
endpackage
module m (input logic clk, input logic a);
  import p2::*;
  assert property (@(posedge clk) pr(a));   // 16 illegal: pr was never imported into p2
  assert property (@(posedge clk) sq(a));   // 17 illegal: sq was never imported into p2
  int b = le(1);                            // 18 illegal: le was never imported into p2
endmodule
'''
R['r22_enum_cross_assign'] = r'''module m;
  typedef enum {A, B} e1_t;
  typedef enum {C, D} e2_t;
  e1_t a;
  e2_t v;
  initial begin
    v = D;               // 8 legal
    v = e2_t'(A);        // 9 legal: cast
    v = a;               // 10 illegal: another enum type, no cast
    v = A;               // 11 illegal: a literal of another enum type, no cast
  end
endmodule
'''
R['r24_package_users'] = r'''package p;
  typedef logic [7:0] byte_t;
  int v = 3;
  function int f(int a);
    return a;
  endfunction
endpackage
package q;
  import p::*;
  byte_t w = byte_t'(v);
endpackage
interface ifc;
  p::byte_t d;
  int a = p::f(1);
endinterface
program prg;
  p::byte_t d;
  int a = p::f(2);
endprogram
checker chk (logic clk);
  int a = p::v;
endchecker
module top;
  import p::*;
  byte_t d;
  int a = f(v);
endmodule
'''
R['r23_import_hier_ref'] = r'''package p;
  int x;
endpackage
module child;
  import p::*;
  int y = x;
endmodule
module top;
  child c();
  int z = c.x;           // 9 illegal: an imported name is not visible by hierarchical reference
endmodule
'''
R['r04_pkg_property_sequence_import'] = r"""package p;
  sequence s1(a);
    a;
  endsequence
  property pr1(a);
    a;
  endproperty
endpackage
module top;
  import p::*;
  logic clk, b;
  sequence s_l(a);
    a;
  endsequence
  property pr_l(a);
    a;
  endproperty
  assert property (@(posedge clk) pr_l(b));   // 17 control: declared in the module
  assert property (@(posedge clk) s_l(b));    // 18 control: declared in the module
  assert property (@(posedge clk) pr1(b));    // 19 legal: wildcard-imported property
  assert property (@(posedge clk) s1(b));     // 20 legal: wildcard-imported sequence
endmodule
"""
R['r05_pkg_property_sequence_qualified'] = r"""package p;
  sequence s1(a);
    a;
  endsequence
  property pr1(a);
    a;
  endproperty
endpackage
module top;
  logic clk, b;
  assert property (@(posedge clk) p::pr1(b));   // 11 legal: fully resolved name
  assert property (@(posedge clk) p::s1(b));    // 12 legal: fully resolved name
endmodule
"""
R['r06_pkg_checker_import'] = r"""package p;
  checker ck(logic a);
  endchecker
endpackage
module top;
  import p::*;
  logic b;
  ck c1(b);              // 8 legal: wildcard-imported checker
endmodule
"""
R['r07_pkg_checker_qualified'] = r"""package p;
  checker ck(logic a);
  endchecker
endpackage
module top;
  logic b;
  p::ck c1(b);           // 8 legal: ps_checker_identifier with a package scope
endmodule
"""
R['r13_bind_later_decl'] = r"""package p;
  int x;
endpackage
module top;
  import p::*;
  if (1) begin : b
    initial x = 1;       // 8 binds to p::x: the block's x is declared later
    int x;               // 9
    initial x = 2;       // 10 binds to the block's x
  end
endmodule
"""
R['r14_bind_later_import'] = r"""package p;
  int x;
  function int f();
    return 1;
  endfunction
endpackage
package p2;
  int x;
endpackage
module top1;
  import p::*;
  if (1) begin : b
    initial x = 1;       // 14 binds to p::x: the import of p2 follows
    import p2::*;        // 15
  end
endmodule
module top2;
  int y;
  if (1) begin : c
    initial y = f();     // 21 binds to top2's f: the import of p follows
    import p::*;         // 22
  end
  function int f();      // 24
    return 2;
  endfunction
endmodule
"""
R['r25_header_import_no_ports_interface'] = r"""package p;
  int x;
endpackage
interface i1 import p::*;
endinterface
"""
R['r26_header_import_no_ports_program'] = r"""package p;
  int x;
endpackage
program pr1 import p::*;
endprogram
"""
only = sys.argv[1:]
for rid, src in R.items():
    if only and rid not in only:
        continue
    d = f'{EV}/chapter-26/repro/{rid}'
    if not os.path.isdir(d):
        subprocess.run(COV + ['repro', '-c', '26', 'new', rid], check=True, stdout=subprocess.DEVNULL)
    import re
    src = '\n'.join(re.sub(r'//\s*\d+\b', lambda m, n=i: '// %d' % n, l, count=1) for i, l in enumerate(src.split('\n'), 1))
    with open(f'{d}/{rid}.sv', 'w', newline='\n') as fh:
        fh.write(src)
print(len(R), 'repros written')
