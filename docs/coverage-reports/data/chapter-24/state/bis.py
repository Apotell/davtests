import sys,os,subprocess,re
HL='D:/Apotelle/davtests/build'
env=dict(os.environ); env['PATH']=HL+'/bin;'+HL+'/lib;'+env['PATH']
def run(name,src):
    d='C:/Users/pmjan/AppData/Local/Temp/claude/s/866244159318/scratchpad/'+name
    os.makedirs(d,exist_ok=True)
    open(d+'/a.sv','w',newline='\n').write(src)
    open(d+'/a.hlc','w').write('-wd . -timescale=1ns/1ns -d db a.sv\n')
    subprocess.run([HL+'/bin/hlc.exe','-wd',d,'-o',d+'/out','-f',d+'/a.hlc','-nostdout'],env=env,capture_output=True)
    log=open(d+'/out/hlc.log',encoding='utf-8',errors='replace').read()
    print('==',name)
    for l in log.splitlines():
        if re.match(r'\[(ERR|WRN|SNT|FTL)',l) and 'CP5815' not in l: print('  ',l[:160])
V={}
V['a_info']='module top; program p; $info("x"); endprogram endmodule\n'
V['b_assert']='module top; logic clk; program p; int x; assert property (@(posedge clk) x == 1); endprogram endmodule\n'
V['c_extern']='module top; extern program p7 (input int a); endmodule\n'
V['d_final']='module top; program p; int x; initial x=1; final x = 0; endprogram endmodule\n'
V['e_class']='module top; program p; class c; int id; endclass c obj = new; endprogram endmodule\n'
V['f_gen_ok']='module top; program p; int x; if (1) begin : g_ok initial x = 1; end endprogram endmodule\n'
V['g_gen_bad']='module top; program p; int x; if (1) begin : g_bad always @(x) x = 0; end endprogram endmodule\n'
V['h_loop_ok']='module top; program p; for (genvar i = 0; i < 2; i++) begin : g_ok initial ; end endprogram endmodule\n'
V['i_gen_module']='module leaf; endmodule module top; program p; for (genvar j = 0; j < 2; j++) begin : g_bad leaf l1 (); end endprogram endmodule\n'
V['j_gen_mod_always']='module top; int x; if (1) begin : g always @(x) x = 0; end endmodule\n'
V['k_nested_prog_if']='module top; program p3 (interface d); initial ; endprogram program p4 (a,b); input a; output b; assign b = a; endprogram endmodule\n'
V['l_p5']='module top; program p5 (.*); initial ; endprogram (* attr *) program p6 import pkg::*; (input int a); initial ; endprogram endmodule package pkg; endpackage\n'
V['m_prog_in_ifc']='interface ifc; logic s; program pi; initial ; endprogram endinterface\n'
for n in (sys.argv[1:] or V): run(n,V[n])
