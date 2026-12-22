import sys,subprocess,re
for f in sys.argv[1:]:
    out=subprocess.run([sys.executable,'D:/Apotelle/davtests/out/coverage-report/inv_filter.py',f],capture_output=True,text=True,encoding='utf-8').stdout.split('\n')
    for l in out:
        if l.startswith('HLC:') or l.startswith('HDR:') or re.match(r'^\s*// (Test for|Source:)',l) or re.match(r'^\s*\d+\| :(name|tags|type)',l) or l.strip()=='//' : continue
        l=re.sub(r'^\s*(\d+)\| ',r'\1| ',l)
        if l.strip().endswith('|') : continue
        if l.startswith('  T '): l=l[:190]
        print(l[:230])
