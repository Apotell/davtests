import re,sys
files=['verdict.md','scope.md','s1.md','s2.md','s3.md','s4.md','s5.md','s6.md','s7.md']
import re
for f in files:
    s=open(f,encoding='utf-8').read()
    nocode=re.sub(r'(?<!`)(`+)(?!`).+?(?<!`)\1(?!`)','',s)
    d=nocode.count('$')
    if d: print(f,'DOLLARS outside code:',d, [nocode[max(0,i-30):i+10] for i in [m.start() for m in re.finditer(r'\$',nocode)][:3]])
    if '\u2026' in s: print(f,'ellipsis char')
    for m in re.finditer(r'\d\.\.\.',s): print(f,'digit...',s[m.start()-20:m.end()+5])
    for m in re.finditer(r'(?<![\\`])\b\w+_\w+',nocode):
        print(f,"underscore",m.group(0))
    for m in re.finditer(r'\b(Same|As above)\b',nocode): print(f,'leans:',nocode[m.start()-20:m.end()+20])
    for ln in s.split('\n'):
        if ln.startswith('| ') and not ln.startswith('|---'):
            raw=re.sub(r'(?<!`)(`+)(?!`).+?(?<!`)\1(?!`)',lambda m:m.group(0).replace('|','\x00'),ln)
            if '\x00' in raw: print(f,'PIPE in code span:',ln[:80])
    hdr=None
    for ln in s.split('\n'):
        if ln.startswith('| ') :
            n=ln.count(' | ')
            if hdr is None: hdr=n
            elif n!=hdr: print(f,'cell count',n,hdr,ln[:60])
        else: hdr=None
print('done')
