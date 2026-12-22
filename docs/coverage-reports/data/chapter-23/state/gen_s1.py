import re,sys
sys.stdout.reconfigure(encoding='utf-8')
rows=[l.rstrip('\n') for l in open('s1_src.txt',encoding='utf-8') if l.strip()]
def esc(m): return m.group(1).replace('_','\\_')
out=[]
for r in rows:
    c=[x.strip() for x in r.split(' | ')]
    assert len(c)==5,(len(c),r[:80])
    c[0]=c[0]
    cells=[re.sub(r'@@(.*?)@@',esc,x) for x in c]
    out.append('| '+' | '.join(cells)+' |')
open('s1_rows.md','w',encoding='utf-8').write('\n'.join(out)+'\n')
import collections
st=collections.Counter(x.split(' | ')[4].strip() for x in rows[:-1])
print(len(rows)-1,st)
