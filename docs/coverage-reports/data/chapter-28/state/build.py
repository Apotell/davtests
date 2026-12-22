import re, collections
ST = ('Partially supported', 'Not supported', 'Not tested', 'Not applicable', 'UNVERIFIED', 'Supported')
def st(c): return next((s for s in ST if c.startswith(s)), c)
E = r'28.3--ic\_err\_instance\_array'; I = r'28.3--ic\_instance\_array'
def rd(n): return open(n, encoding='utf-8').read()
def rows(t):
    out = []
    for l in t.split('\n'):
        if l.startswith('| ') and not l.startswith('|---'):
            c = [x.strip() for x in l.strip().strip('|').split(' | ')]
            out.append(c)
    return out[1:]
s1 = rd('src_s1.md')
r1 = rows(s1)
inside = collections.Counter(); runtime = 0; nocase = 0
for c in r1:
    if c[0].startswith('28.'):
        inside[st(c[-1])] += 1
        if c[3].startswith('Run-time behaviour'): runtime += 1
        if c[2] == 'none' and st(c[-1]) != 'Not applicable': nocase += 1
n = sum(inside.values())
names = {'Supported':'supported','Partially supported':'partially supported','Not supported':'not supported','Not tested':'not tested','UNVERIFIED':'UNVERIFIED'}
s1v = ', '.join('%d %s' % (inside.get(k, 0), v) for k, v in names.items())
s1v = s1v.rsplit(', ', 1); s1v = s1v[0] + ' and ' + s1v[1]
napp = inside.get('Not applicable', 0)
s1c = '%d requirements of clause 28: %s, %d not applicable; plus 2 rows of other clauses, not counted.' % (n, s1v, napp)
print(s1c, 'runtime', runtime, 'nocase', nocase)
c5 = collections.Counter(st(c[-1]) for c in rows(rd('src_s5.md')))
s5c = 'Of the %d subclauses of clause 28, %d are Supported, %d are Partially supported, %d are Not supported, %d are Not tested and %d are Not applicable.' % (sum(c5.values()), c5['Supported'], c5['Partially supported'], c5['Not supported'], c5['Not tested'], c5['Not applicable'])
print(s5c)
sk = rd('../runs/20261218-193521/skeleton.md').split('\n')
msg = {}
for l in sk:
    if l.startswith('| 28.3--ic_err'): msg['E'] = l.split(' | ')[3]
    if l.startswith('| 28.3--ic_instance'): msg['I'] = l.split(' | ')[3]
def fix(t):
    t = t.replace('{E}', E).replace('{I}', I)
    t = t.replace('@MSG_E@', msg['E']).replace('@MSG_I@', msg['I'])
    t = t.replace('@S1COUNTS@', s1c).replace('@S5COUNTS@', s5c)
    t = t.replace('@NREQ@', str(n)).replace('@S1V@', s1v.replace('supported', 'supported', 1)).replace('@NAPP@', str(napp))
    t = t.replace('@RUNTIME@', str(runtime)).replace('@NOCASE@', str(nocase))
    return t
for src, dst in (('s1','s1'),('s2','s2'),('s3','s3'),('s4','s4'),('s5','s5'),('s6','s6'),('s7','s7'),('scope','scope'),('verdict','verdict')):
    t = fix(rd('src_%s.md' % src))
    open(dst + '.md', 'w', encoding='utf-8', newline='\n').write(t)
