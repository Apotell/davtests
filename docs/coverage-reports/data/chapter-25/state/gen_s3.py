import json, re, sys, collections
sys.path.insert(0, '.')
sys.stdout.reconfigure(encoding="utf-8")
exec(open('gen_s2.py', encoding='utf-8').read().split("rows = []")[0])
sk = [c for c in cases if c["status"] == "SKIPPED"]
def esc(s): return s.replace("_", "\\_")
LOG = {
 "BUG-1": "r01: no message for the connection through the generate block (line 13)",
 "BUG-2": "r08: `[ERR:DV8504] Null Actual` for each call through the generic port, none through the named port",
 "BUG-3": "r09: no message for `task a.Read;` (line 6)",
 "BUG-4": "r11: no message for the mismatching `input string raddr` (line 7)",
 "BUG-5": "r16: no message for the mismatch with `AWIDTH-1:0` (line 7); the literal form is reported",
 "BUG-6": "r12 and r13: `[ERR:DL2516]` for the legal `disable`",
 "BUG-7": "r17: no message for `assign r = v.req;` (line 8)",
 "BUG-8": "r18: no message for `v1 < v2` (line 9)",
 "BUG-9": "r19: no message for `virtual h_if v4;` (line 11)",
 "BUG-10": "r07: `[ERR:DL2510] 8:11: Unknown or undefined type \"i::choice\".` for the legal typedef",
 "BUG-11": "r15: no message for `lp_if #(.W(8))` (line 9)",
 "BUG-12": "r05: the size-form range has no left bound (dump lines 122-138)",
 "BUG-13": "r06: no message for `input logic a, input logic a` (line 1)",
 "BUG-14": "r02: neither `c5_if(.*)` nor `m5(.*)` has ports in the dump",
 "BUG-15": "r15: only `[WRN:DV8514] 10:12: Failed to bind \"WIDTH\".`",
 "BUG-16": "r23: no message for `(ch.c => ch.d) = 3;` (line 8)",
 "BUG-17": "r29: the typespec of `bus_if.target` has vpiDefName `bus_if #(.W(8))` and the interface as parent (dump lines 113-118)",
 "BUG-18": "r28: the assertion has `vpiLabel` a_req_gnt and no vpiName (dump line 93)",
}
def bugof(prog, test):
    for b, ps in BUGS.items():
        if prog in ps:
            if prog == "25.8--if_err_subroutines_params":
                return "BUG-11" if "Localparam" in test else "BUG-15"
            if prog == "25.9--if_err_virtual":
                return "BUG-9" if "Hier" in test else None
            if prog in ("25.5--mp_parameterized_interface", "25.9.2--mp_virtual_interface"): return "BUG-17"
            return b
    return None
hb, el, oth = [], [], []
for c in sk:
    p, t = c["program"], c["test"]
    if p in TEST1 and t in TEST1[p]: el.append(c); continue
    if p == "25.6--if_specify_ref_terminal_err": oth.append(c); continue
    hb.append(c)
print(len(hb), len(el), len(oth), file=sys.stderr)
def clean(m):
    m = m.split("\n", 1)[1] if "\n" in m else m
    return re.sub(r"\s+", " ", m).strip()
out = []
out.append("**Caused by HLC bugs** (%d). Each skip message states the bug; the last column gives what the repro or run log shows.\n" % len(hb))
out.append("| Program | Test | Skip message (verbatim) | What the log shows |\n|---|---|---|---|")
for c in hb:
    b = bugof(c["program"], c["test"])
    if b is None: print("NOBUG", c["program"], c["test"], file=sys.stderr); continue
    if c["program"] == "25.5--mp_parameterized_interface" or c["program"] == "25.9.2--mp_virtual_interface": pass
    if c["program"] in ("25.10--if_typedef_localparam_via_port",): lg = LOG["BUG-10"]
    else: lg = LOG[b]
    out.append("| %s | %s | `%s` | %s (%s) |" % (esc(c["program"]), esc(c["test"]), clean(c["msg"]).replace("|", "/"), lg, b))
out.append("\n**Needing the elaborated model** (%d). Each is an error that IEEE 1800-2023 places at elaboration or that depends on the connection of a generic interface port or of a modport chosen at the instance. Every one is skipped by a `GTEST_SKIP()` call that is not gated on `getElaborated()` (TEST-1), and no run produced an elaborated model, so each result is UNVERIFIED. In the default flow HLC prints no message for the illegal line (repros r10, r14, r21, r22 and r26; the defparam case has no repro).\n" % len(el))
out.append("| Program | Tests |\n|---|---|")
g = collections.OrderedDict()
for c in el: g.setdefault(c["program"], []).append(c["test"])
for p, ts in g.items():
    out.append("| %s | %s |" % (esc(p), ", ".join(esc(t) for t in ts)))
out.append("\n**Other skip** (%d).\n" % len(oth))
out.append("| Program | Test | Skip message (verbatim) | What the log shows |\n|---|---|---|---|")
for c in oth:
    out.append("| %s | %s | `%s` | r24: a modport ref terminal and a module ref port both get `[ERR:CP5980] Illegal specify path: r.`; the case compares message identifiers, which the log does not show, so the behaviour is right and the case is a wording matter (OBS-7) |" % (esc(c["program"]), esc(c["test"]), clean(c["msg"])))
open(E + "state/s3_skips.md", "w", encoding="utf-8").write("\n".join(out) + "\n")
