import re,json
from xml.sax.saxutils import escape
rows=[l for l in open('state/s4.md',encoding='utf8').read().split('\n') if re.match(r'\| BUG-(7|8|9|1[0-2]) ',l)]
ids=[87648,87989,88307,88638,89263,89687]
x="<doc node='cc42c764-929c' rev='12' parent='mxdzmfxwtnr.83552' complete='false'><table id='mxdzmfxwtnr.83552' rev='9'><gap blocks='7'/>"
n=0
for rid,l in zip(ids,rows):
    cells=re.split(r'(?<!\\)\|',l.strip().strip('|'))
    x+="<row id='.%d'>"%rid
    for c in cells:
        c=c.strip()
        c=re.sub(r'(`+) ?(.*?) ?\1',r'\2',c).replace('\\_','_')
        n+=1
        x+="<cell id='.%d'><paragraph id='.%d'><text id='.%d'>%s</text></paragraph></cell>"%(n+200000,n+300000,n+400000,escape(c))
    x+="</row>"
x+="</table></doc>"
json.dump({"verdict":"allow","rev":12,"data":{"rev":12,"xml":x,"complete":False,"next":{"kind":"view","from":"mxdzmfxwtnr.90236"}}},open('doc_read_2.txt','w',encoding='utf8'))
print(len(rows))
