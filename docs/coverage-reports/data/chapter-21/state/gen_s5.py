import json, collections, re, sys
E='D:/Apotelle/davtests/out/coverage-report/chapter-21/'
cases=json.load(open(E+'runs/20261218-183102/cases.json',encoding='utf-8'))
progs={p['name']:p['clause'] for p in json.load(open(E+'programs.json',encoding='utf-8'))}
cnt=collections.defaultdict(lambda:[set(),0,0,0])
for c in cases:
    k=cnt[progs[c['program']]]; k[0].add(c['program']); k[1]+=1; k[2]+=c['status']=='PASS'; k[3]+=c['status']=='SKIPPED'
def tests(cl):
    ps=sorted(cnt[cl][0]) if cl in cnt else []
    if not ps: return 'none'
    return ', '.join(ps)
def res(cl):
    if cl not in cnt: return 'No program is counted under %s.'%cl
    p,n,ok,sk=cnt[cl]
    s='%d %s, %d %s: %d PASS'%(len(p),'program' if len(p)==1 else 'programs',n,'case' if n==1 else 'cases',ok)
    return s+(', %d SKIPPED.'%sk if sk else '.')
RT='Run-time behaviour; HLC does not simulate'
FC='File content; HLC does not simulate'
NA='Not applicable'; NT='Not tested'; PS='Partially supported'; SU='Supported'
R=[
('21.1','General',None,'Informative','None',NA),
('21.2','Display system tasks',None,'Informative introduction','None',NA),
('21.2.1','The display and write tasks',None,' The eight calls are modelled with their names and arguments. Repro r03: `$display;` and `$write;` are accepted. The missing newline of `$write` is run time (its case is skipped, TEST-1)','None',SU),
('21.2.1.1','Format specifications',None,'No program is counted under 21.2.1.1. Repro r01: the undefined specifier `%k` and a missing argument are reported (OBS-3). Repros r02 and r16: an unpacked `int` array as an argument or with `%d` is accepted','BUG-1',PS),
('21.2.1.2','Size of displayed data',None,'No program is counted under 21.2.1.2. The width is run time','None',NT),
('21.2.1.3','Unknown and high-impedance values',None,'No program is counted under 21.2.1.3. The display is run time','None',NT),
('21.2.1.4','Strength format',None,'No program is counted under 21.2.1.4. Repro r16: `%v` with a 4-bit vector is accepted, with a scalar it is legal','BUG-2',PS),
('21.2.1.5','Hierarchical name format',None,'No program is counted under 21.2.1.5. The display is run time','None',NT),
('21.2.1.6','Assignment pattern format',None,'No program is counted under 21.2.1.6. The display is run time','None',NT),
('21.2.1.7','String format',None,'No program is counted under 21.2.1.7. Repro r16: `%s` with no argument is reported (OBS-3)','None',NT),
('21.2.2','Strobed monitoring',None,' The four strobe calls are modelled in an always block. When they run is run time','None',SU),
('21.2.3','Continuous monitoring',None,' The six calls are modelled. Repro r03: `$monitoron(1)` and `$monitoroff(a)` are accepted. What the tasks display is run time','BUG-3',PS),
('21.3','File input/output system tasks and system functions',None,'Informative introduction','None',NA),
('21.3.1','Opening and closing files',None,' `$fopen` and `$fclose` are modelled. Repro r04: wrong argument counts and the type `"q"` are accepted. The descriptors are run time','BUG-4',PS),
('21.3.2','File output system tasks',None,' The 16 file output tasks are modelled with the descriptor first. Repro r05: a call with no descriptor is accepted. The output is run time','BUG-5',PS),
('21.3.3','Formatting data to a string',None,'No program is counted under 21.3.3. Repro r06: `$swrite`, `$sformat` and `$sformatf` with legal arguments are accepted, and calls with no format or a constant output are accepted too; the format mismatch of line 13 is reported (OBS-3)','BUG-6',PS),
('21.3.4','Reading data from a file',None,'No program is counted under 21.3.4. The rule on the open type is run time','None',NT),
('21.3.4.1','Reading a character at a time',None,' `$fgetc` and `$ungetc` are modelled. Repro r07: wrong argument counts are accepted. The values are run time','BUG-7',PS),
('21.3.4.2','Reading a line at a time',None,' `$fgets` is modelled. Repro r07: `$fgets(s)` is accepted. The line read is run time','BUG-8',PS),
('21.3.4.3','Reading formatted data',None,' `$fscanf` and `$sscanf` are modelled. Repros r07 and r15: wrong argument counts and `%d` into an unpacked array are accepted. The matching is run time','BUG-9',PS),
('21.3.4.4','Reading binary data',None,' `$fread(c, fd)` is modelled. Repros r07 and r20: `$fread(c)` and a fifth argument are accepted; the memory forms are legal. The data read is run time','BUG-10',PS),
('21.3.5','File positioning',None,' `$ftell`, `$fseek` and `$rewind` are modelled. Repro r08: wrong argument counts are accepted. The positions are run time','BUG-11',PS),
('21.3.6','Flushing output',None,' `$fflush()` is modelled. Repro r08: `$fflush(fd, fd)` is accepted. The flush is run time','BUG-12',PS),
('21.3.7','I/O error status',None,' `$ferror(fd, str)` is modelled. Repro r08: `$ferror(fd)` is accepted. The error text is run time','BUG-13',PS),
('21.3.8','Detecting EOF',None,' `$feof(fd)` is modelled. Repro r08: `$feof()` is accepted. The result is run time','BUG-14',PS),
('21.4','Loading memory array data from a file',None,' `$readmemb` and `$readmemh` are modelled with a file name variable and a memory. Repros r09 and r18: wrong argument counts, a scalar memory, a range on a higher dimension and an address outside a slice are accepted. The load is run time','BUG-15, BUG-16',PS),
('21.4.1','Reading packed data',None,'No program is counted under 21.4.1. Repro r18: dynamic arrays, queues and an integral-index associative array are accepted; a string-indexed associative array is accepted too','BUG-17',PS),
('21.4.2','Reading 2-state types',None,'No program is counted under 21.4.2. The range error is run time','None',NT),
('21.4.3','File format considerations for multidimensional unpacked arrays',None,'No program is counted under 21.4.3. Repro r18: a two-dimensional memory is accepted. The file format is run time','None',NT),
('21.5','Writing memory array data to a file',None,'No program is counted under 21.5. Repro r10: `$writememb` and `$writememh` with legal arguments are accepted; wrong argument counts and a scalar memory are accepted too','BUG-18',PS),
('21.5.1','Writing packed data',None,'No program is counted under 21.5.1. The data written is run time','None',NT),
('21.5.2','Writing 2-state types',None,'No program is counted under 21.5.2. The data written is run time','None',NT),
('21.5.3','Writing addresses to output file',None,'No program is counted under 21.5.3. The file content is run time','None',NT),
('21.6','Command line input',None,' `$test$plusargs` and `$value$plusargs` are modelled. Repro r11: wrong argument counts and the format `%q` are accepted. The matching is run time','BUG-19',PS),
('21.7','Value change dump (VCD) files',None,'Informative introduction','None',NA),
('21.7.1','Creating 4-state VCD file',None,' Seven dump tasks are modelled by 21.7--dumpfile, counted here for the subclauses 21.7.1.1 to 21.7.1.6. A pointer to the tasks of those subclauses','None',NA),
('21.7.1.1','Specifying name of dump file ($dumpfile)','21.7--dumpfile','No program is counted under 21.7.1.1; 21.7--dumpfile (counted under 21.7.1) models `$dumpfile("out.vcd")`. Repro r12: a second argument is accepted','BUG-20',PS),
('21.7.1.2','Specifying variables to be dumped ($dumpvars)','21.7--dumpfile','No program is counted under 21.7.1.2; 21.7--dumpfile (counted under 21.7.1) models `$dumpvars;`. Repros r12 and r14: the forms with a module or a variable are legal and an undeclared name is reported. Which variables are dumped is run time','None',SU),
('21.7.1.3','Stopping and resuming the dump ($dumpoff/$dumpon)','21.7--dumpfile','No program is counted under 21.7.1.3; 21.7--dumpfile (counted under 21.7.1) models both calls. Repro r12: an argument is accepted','BUG-20',PS),
('21.7.1.4','Generating a checkpoint ($dumpall)','21.7--dumpfile','No program is counted under 21.7.1.4; 21.7--dumpfile (counted under 21.7.1) models the call. Repro r12: an argument is accepted','BUG-20',PS),
('21.7.1.5','Limiting size of dump file ($dumplimit)','21.7--dumpfile','No program is counted under 21.7.1.5; 21.7--dumpfile (counted under 21.7.1) models the call. Repro r12: no argument and two arguments are accepted','BUG-20',PS),
('21.7.1.6','Reading dump file during simulation ($dumpflush)','21.7--dumpfile','No program is counted under 21.7.1.6; 21.7--dumpfile (counted under 21.7.1) models the call. Repro r12: an argument is accepted','BUG-20',PS),
('21.7.2','Format of 4-state VCD file',None,'Informative heading','None',NA),
('21.7.2.1','Syntax of 4-state VCD file',None,'No program is counted under 21.7.2.1. '+FC,'None',NT),
('21.7.2.2','Formats of variable values',None,'No program is counted under 21.7.2.2. '+FC,'None',NT),
('21.7.2.3','Description of keyword commands',None,'No program is counted under 21.7.2.3. '+FC,'None',NT),
('21.7.3','Creating extended VCD file',None,'Informative heading','None',NA),
('21.7.3.1','Specifying dump file name and ports to be dumped ($dumpports)','21.7--dumpports','No program is counted under 21.7.3.1; 21.7--dumpports (counted under 21.7.3) models `$dumpports(top, fname)`. Repro r13: a string literal and r14: a variable or an undeclared name as scope are reported (OBS-3). Repro r19: a repeated scope or file name is accepted','BUG-21',PS),
('21.7.3.2','Stopping and resuming the dump ($dumpportsoff/$dumpportson)','21.7--dumpports','No program is counted under 21.7.3.2; 21.7--dumpports (counted under 21.7.3) models both calls. Repro r13: two arguments are accepted','BUG-22',PS),
('21.7.3.3','Generating a checkpoint ($dumpportsall)','21.7--dumpports','No program is counted under 21.7.3.3; 21.7--dumpports (counted under 21.7.3) models the call. Repro r13: two arguments are accepted','BUG-22',PS),
('21.7.3.4','Limiting size of dump file ($dumpportslimit)','21.7--dumpports','No program is counted under 21.7.3.4; 21.7--dumpports (counted under 21.7.3) models the call. Repro r13: no argument is accepted','BUG-22',PS),
('21.7.3.5','Reading dump file during simulation ($dumpportsflush)','21.7--dumpports','No program is counted under 21.7.3.5; 21.7--dumpports (counted under 21.7.3) models the call. Which buffers are flushed is run time','None',SU),
('21.7.3.6','Description of keyword commands',None,'No program is counted under 21.7.3.6. '+FC,'None',NT),
('21.7.3.6.1','$vcdclose',None,'No program is counted under 21.7.3.6.1. '+FC,'None',NT),
('21.7.3.7','General rules for extended VCD system tasks',None,'No program is counted under 21.7.3.7. Repro r13: `$dumpports;` is accepted. The rules are run time','None',NT),
('21.7.4','Format of extended VCD file',None,'Informative heading','None',NA),
('21.7.4.1','Syntax of extended VCD file',None,'No program is counted under 21.7.4.1. '+FC,'None',NT),
('21.7.4.2','Extended VCD node information',None,'No program is counted under 21.7.4.2. '+FC,'None',NT),
('21.7.4.3','Value changes',None,'No program is counted under 21.7.4.3. '+FC,'None',NT),
('21.7.4.3.1','State characters',None,'No program is counted under 21.7.4.3.1. '+FC,'None',NT),
('21.7.4.3.2','Drivers',None,'No program is counted under 21.7.4.3.2. '+FC,'None',NT),
('21.7.4.4','Extended VCD file format example',None,'Informative example','None',NA),
('21.7.5','VCD SystemVerilog type mappings',None,'No program is counted under 21.7.5. '+FC,'None',NT),
]
outl=[l.split(' ',1)[0] for l in open(E+'lrm_outline.txt',encoding='utf-8').read().split('\n') if l.strip()]
assert [r[0] for r in R]==outl,(set(outl)^set(r[0] for r in R))
out=[]
for cl,feat,t,r,bug,st in R:
    if t is None: t=tests(cl)
    if r.startswith(' '): r=res(cl)+r
    elif r.startswith('No program') or r.startswith('Informative'): pass
    feat=feat.replace('$','`$').replace('(`$','(`$') if False else feat
    feat=re.sub(r'\((\$[^)]*)\)',r'(`\1`)',feat)
    if feat=='$vcdclose': feat='`$vcdclose`'
    out.append(f'| {cl} | {feat} | {t} | {r} | {bug} | {st} |')
open('s5_rows.md','w',encoding='utf-8').write('\n'.join(out)+'\n')
c=collections.Counter(r[5] for r in R); print(len(R),c)
