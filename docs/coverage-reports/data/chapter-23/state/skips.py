import json,re,sys
sys.stdout.reconfigure(encoding='utf-8')
E='D:/Apotelle/davtests/out/coverage-report/chapter-23/'
cases=json.load(open(E+'runs/20261218-183440/cases.json',encoding='utf-8'))
sk=[c for c in cases if c['status']=='SKIPPED']
print(sk[0].keys())
for c in sk:
    m=re.match(r'(.*?):(\d+)\n(.*)',c['msg'],re.S)
    f,l,msg=m.group(1),int(m.group(2)),m.group(3)
    lines=open(f,encoding='utf-8').read().split('\n')
    t=lines[l-1].strip()
    prev=lines[l-2].strip()
    print(c['program'],c['test'],'|',t[:70],'|',prev[:60])
