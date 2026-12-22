import sys,re
for f in sys.argv[1:]:
    mode=None
    bp=[]
    out=[]
    for l in open(f,encoding='utf-8',errors='replace'):
        l=l.rstrip('\n')
        if l.startswith('######## '): out.append(l[9:].split()[0]); continue
        if l.startswith('HLC:'): out.append(l); continue
        if l.startswith('SV '): mode='sv'; continue
        if l.startswith('HDR:'): mode='hdr'; continue
        if mode=='sv':
            m=re.match(r'^\s*(\d+)\| (.*)$',l)
            if m:
                n,b=m.groups()
                if re.match(r'\s*(:name:|:description:|:tags:|:type:|:should|:defines|:timeout|:top|:assert|:results|:rc|:incdirs)',b) and not b.strip().startswith(':should') : continue
                if b.strip()=='' : continue
                out.append('  %s| %s'%(n,b[:110]))
            continue
        if mode=='hdr':
            if l.startswith('  T '):
                nm=l[4:].split(':')[0]
                if re.match(r'(ModuleTop|DesignHasExactlyOneModuleTop|CompilerReportsZeroErrors|TopIsTheOnlyTopLevelInstance|ModuleTopHas)',nm): bp.append(nm); continue
                out.append('  T '+nm+(' [SKIP]' if 'GTEST_SKIP' in l else '')+(' [elab-gated]' if 'gated on' in l else ''))
            elif 'Sec' in l or 'IEEE' in l:
                out.append('  H'+l.strip()[:110])
    out.append('  [boilerplate cases %d: %s]'%(len(bp),','.join(bp)[:150]))
    print('\n'.join(out)); print()
