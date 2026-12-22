import json, re, sys
sys.stdout.reconfigure(encoding="utf-8")
E = "D:/Apotelle/davtests/out/coverage-report/chapter-27/"
cases = json.load(open(E + "runs/20261218-194208/cases.json", encoding="utf-8"))
bug = {}
for l in open(E + "state/s2_rows.md", encoding="utf-8"):
    c = l.split(" | ")
    p = c[0][2:].split(" · ")[0].replace("\\_", "_")
    m = re.search(r"BUG-\d+", c[-1])
    if m: bug[p] = m.group(0)
REPRO = {1:"r20",2:"r01",3:"r23",4:"r02",5:"r03",6:"r04 and r10",7:"r05",8:"r06",9:"r07",10:"r08",11:"r09",12:"r11",13:"r12",14:"r13",15:"r14",16:"r21",17:"r16",18:"r17",19:"r18",20:"r19"}
def e(s): return s.replace("_", "\\_")
def msg(c): return " ".join(c["msg"].split("\n")[1:]).strip()
bs, el, ot = [], [], []
for c in cases:
    if c["status"] != "SKIPPED": continue
    m = msg(c)
    if "needs the elaborated model" in m:
        el.append("| %s | %s | %s |" % (e(c["program"]), e(c["test"]), m))
    elif "UnnamedHierRef" in c["suite"]:
        n = "27.4" if c["program"].startswith("27.4") else "27.5"
        ot.append("| %s | %s | %s | HLC reports the warning DV8514 `Failed to bind` and no error (OBS-4, TEST-3, repro r15) |" % (e(c["program"]), e(c["test"]), m))
    else:
        b = bug[c["program"]]
        bs.append("| %s | %s | %s | %s: repro %s gives no message for the illegal construct |" % (e(c["program"]), e(c["test"]), m, b, REPRO[int(b[4:])]))
open(E + "state/s3_ot.md", "w", encoding="utf-8").write("\n".join(ot) + "\n")
open(E + "state/s3_bs.md", "w", encoding="utf-8").write("\n".join(bs) + "\n")
open(E + "state/s3_el.md", "w", encoding="utf-8").write("\n".join(el) + "\n")
print(len(bs), len(el), len(ot))
