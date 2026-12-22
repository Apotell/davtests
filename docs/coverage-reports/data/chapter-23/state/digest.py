import re,sys,json
sys.stdout.reconfigure(encoding='utf-8')
E='D:/Apotelle/davtests/out/coverage-report/chapter-23/'
progs=json.load(open(E+'programs.json',encoding='utf-8'))
sk=open(E+'runs/20261218-183440/skeleton.md',encoding='utf-8').read()
msgs={}
for l in sk.split('\n'):
    m=re.match(r'\| (\S+) · (\d+)/(\d+)[^|]*\| \? \| \? \| (.*) \| \? \|$',l)
    if m: msgs[m.group(1)]=m.group(4)
a,b=int(sys.argv[1]),int(sys.argv[2])
for p in progs[a:b]:
    n=p['name']
    L=open(E+'inventory/'+n+'.txt',encoding='utf-8').read().split('\n')
    sv=[];tests=[]
    ins=False
    for l in L:
        if l.startswith('SV '): ins=True;continue
        if l.startswith('HDR:'): ins=False
        if ins:
            m=re.match(r'\s*\d+\| (.*)',l)
            if m: sv.append(m.group(1))
        if l.startswith('  T '):
            nm=l[4:].split(':',1)[0]
            ev=re.findall(r'EventType::(\w+)',l)
            kind='S' if 'GTEST_SKIP' in l else ''
            tests.append(nm+('['+','.join(dict.fromkeys(ev))+']' if ev else '')+kind)
    code=[x for x in sv if not re.match(r'\s*(//|/\*|\*/|\*|$|:|Copyright|Licensed|you may|You may|http|Unless|distributed|WITHOUT|See the|limitations)',x)]
    cm=' '.join(x.strip().lstrip('/ ') for x in sv if x.strip().startswith('//'))
    cm=cm[:200]
    ext=p['hlc_args'].replace('-wd ../../../../tests/Google/chapter-23','').replace('-timescale=1ns/1ns -d ast -d db','').strip()
    ext=re.sub(r'\S+\.sv$','',ext).strip()
    print('## %s [%s] opts:%s'%(n,p['clause'],ext))
    print(' C:',cm)
    print(' V:',' ; '.join(x.strip() for x in code)[:260])
    print(' T:',', '.join(tests)[:520])
    print(' M:',msgs.get(n,'?')[:300])
