import importlib.util, sys, json, xml.etree.ElementTree as ET
spec = importlib.util.spec_from_file_location('cov', 'C:/Users/pmjan/.claude/skills/lrm-coverage-report/scripts/cov.py')
cov = importlib.util.module_from_spec(spec); spec.loader.exec_module(cov)
orig = cov.doc_root
def merged(files):
    base = orig(files)
    pages = []
    for f in files:
        raw = cov.rtext(f)
        j, _ = json.JSONDecoder().raw_decode(raw.lstrip())
        pages.append(ET.fromstring(j.get('data', j).get('xml', '')))
    ids = {}
    for r in pages[1:]:
        for e in r:
            if e.tag in ('table', 'list') and e.get('id'):
                ids[cov.sid(e.get('id'))] = e
    for i, ch in enumerate(list(base)):
        k = cov.sid(ch.get('id')) if ch.get('id') else None
        if ch.tag in ('table', 'list') and k in ids and len(ids[k]) >= len(ch):
            base[i] = ids[k]
    # drop top-level cap gaps whose block now exists
    have = {cov.sid(e.get('id')) for e in base.iter() if e.get('id')}
    for p in list(base.iter()):
        for g in [g for g in p if g.tag == 'gap' and g.get('cap') == 'true' and cov.sid(g.get('from')) in have]:
            p.remove(g)
    return base
cov.doc_root = merged
sys.argv = ['cov.py', '-e', 'D:/Apotelle/davtests/out/coverage-report', 'lint', '-c', '26'] + sys.argv[1:]
cov.main()
