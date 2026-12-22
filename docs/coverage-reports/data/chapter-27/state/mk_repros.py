import os, subprocess, sys
EV = 'D:/Apotelle/davtests/out/coverage-report'
COV = ['python', 'C:/Users/pmjan/.claude/skills/lrm-coverage-report/scripts/cov.py', '-e', EV]
R = {}
R['r01_modport_in_generate'] = '''interface bus;
  logic req;
  modport ok (input req);
  if (1) begin : g
    modport mp (input req);
  end
endinterface
'''
R['r02_region_in_block'] = '''module m;
  generate
    logic ok;
  endgenerate
  if (1) begin : g
    generate
      logic a;
    endgenerate
  end
endmodule
'''
R['r03_region_nested'] = '''module m;
  generate
    generate
      logic a;
    endgenerate
  endgenerate
endmodule
'''
R['r04_nonconst_scheme'] = '''module m (input logic s);
  int n = 2;
  parameter int P = 1;
  if (P) begin : ok
    logic a;
  end
  if (s) begin : g
    logic b;
  end
  for (genvar i = 0; i < n; i++) begin : f
    logic c;
  end
endmodule
'''
R['r05_assign_index_in_block'] = '''module m;
  genvar i;
  int x;
  initial x = 5;
  for (i = 0; i < 2; i = i + 1) begin : b
    initial i = 5;
  end
endmodule
'''
R['r06_index_binding'] = '''module m;
  genvar i;
  logic [3:0] w;
  for (i = 0; i < 4; i = i + 1) begin : blk
    localparam int K = i;
    assign w[i] = 1'b0;
  end
  logic [31:0] L;
  assign L = blk[2].i;
endmodule
'''
R['r07_genvar_outside'] = '''module m;
  genvar i;
  int w;
  for (i = 0; i < 2; i = i + 1) begin : b
  end
  assign w = i;
endmodule
'''
R['r08_index_not_genvar'] = '''module m;
  genvar j;
  int k;
  for (j = 0; j < 2; j = j + 1) begin : ok
  end
  for (k = 0; k < 2; k = k + 1) begin : b
  end
endmodule
'''
R['r09_init_inc_mismatch'] = '''module m;
  genvar i, j;
  for (i = 0; i < 2; i = i + 1) begin : ok
  end
  for (i = 0; i < 2; j = j + 1) begin : b
  end
endmodule
'''
R['r10_init_nonconst'] = '''module m;
  genvar i;
  int s = 1;
  for (i = 1; i < 4; i = i + 1) begin : ok
  end
  for (i = s; i < 4; i = i + 1) begin : b
  end
endmodule
'''
R['r11_init_self_ref'] = '''module m;
  genvar i;
  for (i = 0; i < 2; i = i + 1) begin : ok
  end
  for (i = i + 1; i < 2; i = i + 1) begin : b
  end
endmodule
'''
R['r12_name_conflict_array'] = '''module m;
  genvar i;
  for (i = 1; i < 5; i = i + 1) begin : a
  end
  for (i = 10; i < 15; i = i + 1) begin : c
  end
  for (i = 10; i < 15; i = i + 1) begin : a
  end
endmodule
'''
R['r13_name_conflict_var'] = '''module m;
  genvar i;
  logic a;
  for (i = 1; i < 0; i = i + 1) begin : a
  end
endmodule
'''
R['r14_nested_same_genvar'] = '''module m;
  genvar i, j;
  for (i = 0; i < 5; i = i + 1) begin : ok
    for (j = 0; j < 5; j = j + 1) begin : inner
    end
  end
  for (i = 0; i < 5; i = i + 1) begin : a
    for (i = 0; i < 5; i = i + 1) begin : b
    end
  end
endmodule
'''
R['r15_unnamed_hier_ref'] = '''module m_loop;
  genvar i;
  for (i = 0; i < 2; i = i + 1) begin : b
    logic v;
  end
  for (i = 0; i < 2; i = i + 1)
    logic u;
  logic x, y, z;
  assign x = b[0].v;
  assign y = genblk2[0].u;
endmodule
module m_cond;
  if (1) begin : g
    logic v;
  end
  if (1) begin
    logic u;
  end
  logic x, y;
  assign x = g.v;
  assign y = genblk2.u;
endmodule
'''
R['r16_cond_name_other_construct'] = '''module m #(parameter int P = 0) ();
  if (P == 0) begin : ok
    logic a;
  end
  else begin : ok
    logic b;
  end
  if (P == 0) begin : g
    logic c;
  end
  if (P == 1) begin : g
    logic d;
  end
endmodule
'''
R['r17_cond_name_vs_decl'] = '''module m;
  logic g;
  if (0) begin : g
    logic a;
  end
endmodule
'''
R['r18_direct_nesting_name'] = '''module m_bad #(parameter int P = 1, Q = 0) ();
  logic u1;
  if (P == 1)
    if (Q == 0) begin : u1
      logic a;
    end
endmodule
module m_ok #(parameter int P = 1, Q = 0) ();
  logic u1;
  if (P == 1) begin : outer
    if (Q == 0) begin : u1
      logic a;
    end
  end
endmodule
'''
R['r19_program_generate'] = '''program prg #(parameter int N = 2) ();
  if (N == 2) begin : two
    int cnt;
  end
  for (genvar i = 0; i < N; i++) begin : each
    int v;
  end
  initial two.cnt = 0;
  $info("N is %0d", N);
endprogram
'''
R['r20_genblock_items'] = '''module m (input logic clk, input logic a);
  if (1) begin : g
    logic [3:0] n;
    covergroup cg @(posedge clk);
      coverpoint n;
    endgroup
    property p_a;
      @(posedge clk) a |-> ##1 a;
    endproperty
    ap: assert property (p_a);
  end
endmodule
module m_let;
  if (1) begin : gl
    let inc(x) = x + 1;
  end
endmodule
'''
R['r21_case_direct_nesting'] = '''module m #(parameter int P = 0, Q = 1) ();
  case (P)
    0:
      case (Q)
        0: begin : u logic a; end
        default: begin : u logic b; end
      endcase
    default: begin : u
      logic c;
    end
  endcase
endmodule
module m2 #(parameter int P = 0) ();
  case (P)
    0: if (P == 0) begin : v logic d; end
    default: begin : w logic e; end
  endcase
endmodule
'''
R['r22_dimm_example'] = '''module sms_08b216t0 (input clk);
  task read_mem(input [31:0] address, output [15:0] data);
  endtask
endmodule
module dimm (input clk);
  parameter [31:0] MEM_WIDTH = 16, MEM_SIZE = 8;
  genvar i;
  case ({MEM_SIZE, MEM_WIDTH})
    {32'd8, 32'd16}:
      begin : memory
        for (i = 0; i < 4; i = i + 1) begin : word16
          sms_08b216t0 p (.clk(clk));
        end
        task read_mem;
          input [31:0] address;
          output [63:0] data;
          begin
            word16[3].p.read_mem(address, data[63:48]);
          end
        endtask
      end
  endcase
endmodule
'''
R['r23_extern_in_module_generate'] = '''module m;
  if (1) begin : g
    extern function void f();
  end
endmodule
'''
only = sys.argv[1:]
for rid, src in R.items():
    if only and rid not in only:
        continue
    d = f'{EV}/chapter-27/repro/{rid}'
    if not os.path.isdir(d):
        subprocess.run(COV + ['repro', '-c', '27', 'new', rid], check=True, stdout=subprocess.DEVNULL)
    with open(f'{d}/{rid}.sv', 'w', newline='\n') as fh:
        fh.write(src)
print(len(R), 'repros written')
