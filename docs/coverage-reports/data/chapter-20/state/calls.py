import re,sys
for f in sys.argv[1:]:
    lines=open(f,encoding='utf-8',errors='replace').read().split('\n')
    res={}
    for i,l in enumerate(lines):
        m=re.search(r'\b(SysTaskCall|SysFuncCall) name:(\S+) start:(\d+):',l)
        if m:
            ind=len(l)-len(l.lstrip())
            tf=None
            for k in range(i+1,min(i+6,len(lines))):
                mm=re.search(r'vpiTaskFunc: (\w+) name:(\S+)',lines[k])
                if mm: tf=mm.group(1); break
            res.setdefault(m.group(2),set()).add((tf or 'NONE'))
    print(f.split('/')[0], ' '.join(f"{k}={'/'.join(sorted(v))}" for k,v in sorted(res.items())))
