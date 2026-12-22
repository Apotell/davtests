import sys,re
sys.stdout.reconfigure(encoding="utf-8")
for f in sys.argv[1:]:
    sv=False;hdr=0;sec=''
    print('####',re.sub(r'.*[\\/]','',f)[:-4])
    for l in open(f,encoding='utf-8',errors='replace'):
        l=l.rstrip('\n')
        if l.startswith('SV '): sec='sv';continue
        if l.startswith('HDR:'): sec='hdr';continue
        if sec=='sv':
            m=re.match(r'\s*(\d+)\| (.*)',l)
            if not m: continue
            n,t=m.groups()
            if re.match(r'\s*(:name:|:tags:|:type:|:description:|//\s*(Copyright|Licensed|you may|Unless|distributed|WITHOUT|See|limit|http)|/\*|\*/|Copyright|Licensed|you may|You may|http|Unless|distributed|WITHOUT|See the|limitations|:should)',t) or not t.strip(): continue
            if int(n)<22 and not t.startswith(' ') and ':' in t[:3]: continue
            print(n+'|'+t)
        elif sec=='hdr':
            if l.startswith('  T '):
                sec='t'
            elif hdr<6 and not l.strip().startswith('// Source'):
                print('H'+l.strip()[:170]);hdr+=1;continue
        if sec=='t' and l.startswith('  T '):
            name,_,rest=l[4:].partition(': ')
            print('  T',name,'::',rest[:int(__import__('os').environ.get('W','110'))])
