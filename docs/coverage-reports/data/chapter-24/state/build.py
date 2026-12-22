import re
def esc(s):
    out=[];parts=re.split(r'(`[^`\n]*`)',s)
    for p in parts:
        out.append(p if p.startswith('`') else re.sub(r'(?<!\\)_',r'\\_',p))
    return ''.join(out)
for a,b in [('verdict','verdict'),('scope','scope'),('s1','s1'),('s2','s2'),('s3','s3'),('s4','s4'),('s5','s5'),('s6','s6'),('s7','s7')]:
    src=open(a+'_src.md',encoding='utf-8').read().replace('\r','')
    # keep table-leading raw
    open(b+'.md','w',encoding='utf-8',newline='\n').write(esc(src))
