import re,sys
for f in ['verdict','scope','s1','s2','s3','s4','s5','s6','s7']:
    p=f+'.md'; s=open(p,encoding='utf-8').read()
    out=[];fence=False
    for ln in s.split('\n'):
        if ln.startswith('```'): fence=not fence; out.append(ln); continue
        if fence: out.append(ln); continue
        parts=re.split(r'(`[^`\n]*`)',ln)
        for i in range(0,len(parts),2):
            parts[i]=re.sub(r'(?<!\\)_','\\\\_',parts[i])
        out.append(''.join(parts))
    open(p,'w',encoding='utf-8').write('\n'.join(out))
