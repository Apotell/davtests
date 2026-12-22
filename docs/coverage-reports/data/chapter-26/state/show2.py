import sys,subprocess,re
for f in sys.argv[1:]:
    out=subprocess.run([sys.executable,'D:/Apotelle/davtests/out/coverage-report/inv_filter.py',f],capture_output=True,text=True,encoding='utf-8').stdout.split('\n')
    for l in out:
        if l.startswith('HLC:') or l.startswith('HDR:') or re.match(r'^\s*//',l) or l.strip()=='' : continue
        if re.match(r'^\s*\d+\| :(name|tags|type)',l) or l.startswith('SV '): continue
        l=re.sub(r'^\s*(\d+)\| ',r'\1| ',l)
        if re.match(r'^\d+\| ?$',l): continue
        if l.startswith('#'): l=l.split('target')[0]
        if l.startswith('  T '): l=l[:135]
        print(l[:150])
