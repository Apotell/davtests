import re,sys
def fix(s):
    out=[]
    for ln in s.split('\n'):
        parts=re.split(r'(`[^`\n]*`)',ln)
        parts=[p if p.startswith('`') else re.sub(r'(?<![\w])(26\.\d--[\w\\\-]+|pkg\\?_[\w\\]+)',lambda m:m.group(0).replace('\\_','_').replace('_','\\_'),p) for p in parts]
        parts=[p if p.startswith('`') else re.sub(r'\b([A-Za-z][A-Za-z0-9]*(?:_[A-Za-z0-9]+)+)\b',lambda m:m.group(1).replace('_','\\_'),p) for p in parts]
        out.append(''.join(parts))
    return '\n'.join(out)
for f in sys.argv[1:]:
    s=open(f,encoding='utf-8').read()
    open(f,'w',encoding='utf-8',newline='\n').write(fix(s))
