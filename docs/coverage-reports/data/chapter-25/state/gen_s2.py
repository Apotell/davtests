import json, re, sys, collections
sys.stdout.reconfigure(encoding="utf-8")
E = "D:/Apotelle/davtests/out/coverage-report/chapter-25/"
RUN = E + "runs/20261218-183134/"
cases = json.load(open(RUN + "cases.json", encoding="utf-8"))
progs = {p["name"]: p for p in json.load(open(E + "programs.json", encoding="utf-8"))}
skel = {}
order = []
for line in open(RUN + "skeleton.md", encoding="utf-8"):
    m = re.match(r"\| (\S+) \S (\S+)", line)
    if m and m.group(1) != "Program":
        cells = [c.strip() for c in line.strip().strip("|").split(" | ")]
        order.append(m.group(1))
        skel[m.group(1)] = cells
by = collections.defaultdict(list)
for c in cases:
    by[c["program"]].append(c)
def esc(s): return s.replace("_", "\\_")
def desc(name):
    for l in open(E + "inventory/" + name + ".txt", encoding="utf-8", errors="replace"):
        m = re.search(r":description: (.*)", l)
        if m: return m.group(1).strip()
    return ""
BUGS = {
 "BUG-1": ["25.3--if_conn_through_generate_err"],
 "BUG-2": ["25.7--if_tasks_functions","25.7.1--if_task_generic_port","25.7.2--mp_import_by_name","25.7.3--mp_import_prototype_export","25.7.4--mp_extern_forkjoin"],
 "BUG-3": ["25.7.3--if_hier_task_not_exported_err"],
 "BUG-4": ["25.7.4--if_forkjoin_prototype_mismatch_err"],
 "BUG-5": ["25.8--if_param_prototype_width_mismatch_err"],
 "BUG-6": ["25.7.4--if_disable_forkjoin_via_interface","25.7.4--if_disable_forkjoin_via_module"],
 "BUG-7": ["25.9--if_virtual_cont_assign_err"],
 "BUG-8": ["25.9--if_virtual_relational_op_err"],
 "BUG-9": ["25.9--if_err_virtual"],
 "BUG-10": ["25.10--if_typedef_localparam_via_port","25.5--mp_unused_and_attributes"],
 "BUG-11": ["25.8--if_err_subroutines_params"],
 "BUG-12": ["25.3--if_inst_arrays_generate","25.3.3--if_module_port_generic_arrays","25.5--mp_interface_arrays","25.9--if_virtual_interface"],
 "BUG-13": ["25.4--if_err_ports"],
 "BUG-14": ["25.3--if_decl_header_extras"],
 "BUG-15": ["25.8--if_err_subroutines_params"],
 "BUG-16": ["25.6--if_specify_input_dest_err"],
 "BUG-17": ["25.5--mp_parameterized_interface","25.9.2--mp_virtual_interface"],
 "BUG-18": ["25.3--if_item_advanced"],
}
TEST1 = {  # program -> skipped elaboration-only cases
 "25.5--mp_err_access_not_in_modport": ["ModportAtInstanceHidesSignal"],
 "25.7.2--if_modport_conn_task_not_imported_err": ["ReportsTaskNotListedInModport","CompilerReportsAnError"],
 "25.7.3--if_export_not_defined_err": ["CompilerReportsAnError"],
 "25.7.3--if_export_prototype_mismatch_err": ["ReportsPrototypeMismatch","CompilerReportsAnError"],
 "25.7.3--mp_err_export": ["MissingExportedTaskIsRejected","ExportTypeMismatchIsRejected","ExportCountMismatchIsRejected","DoubleExportIsRejected","TaskForExportedFunctionIsRejected"],
 "25.7.4--if_extern_task_multi_export_err": ["CompilerReportsAnError"],
 "25.7.4--if_multi_export_function_err": ["CompilerReportsAnError"],
 "25.7.4--if_multi_export_no_forkjoin_err": ["CompilerReportsAnError"],
 "25.9--if_err_virtual": ["OutsideDefparamIsRejected"],
 "25.10--if_hier_undeclared_member_err": ["ErrorOnReferenceLine","CompilerReportsAnError"],
 "25.10--if_modport_hides_member_err": ["ErrorOnAccessLine","CompilerReportsAnError"],
}
STALE = {
 "25.3--if_decl_placement": "HierarchicalAccessThroughNestedInstance",
 "25.3.2--if_module_port_more": "NonAnsiInterfacePort",
 "25.5.4--mp_expressions_advanced": "UserAccess",
 "25.5.5--mp_clocking_blocks": "CompilesWithoutErrors",
 "25.6--mp_specify_block": "PathTypeAndPolarity and SetupCheck",
 "25.7.4--mp_extern_forkjoin": "ExternAccessTypes",
 "25.8--if_param_override": "NamedVsPositional",
}
def cut(m):
    m = re.sub(r"expecting \{[^}]*\}", "expecting {token list cut}", m)
    return m
def msgs(name):
    c = skel[name][3]
    if c.strip() == "none": return [], "none"
    ms = re.findall(r"`([^`]*)`", c)
    return ms, " • ".join("`%s`" % cut(m) for m in ms)
rows = []
OBS = collections.defaultdict(list)
for name in order:
    cs = by[name]
    npass = sum(c["status"] == "PASS" for c in cs)
    sk = [c["test"] for c in cs if c["status"] == "SKIPPED"]
    fl = [c["test"] for c in cs if c["status"] == "FAIL"]
    head = esc(name) + " · %d/%d" % (npass, len(cs))
    if sk: head += ", %d skipped" % len(sk)
    if fl: head += ", %d failed" % len(fl)
    passed = [c["test"] for c in cs if c["status"] == "PASS"]
    col2 = "Fixture: " + desc(name).replace("|", "/") + " • Passing cases: " + ", ".join(esc(t) for t in passed[:7])
    if len(passed) > 7: col2 += " and %d more" % (len(passed) - 7)
    if not passed: col2 = "Fixture: " + desc(name) + " • No case passes"
    if sk: col2 += " • Skipped: " + ", ".join(esc(t) for t in sk)
    if fl: col2 += " • Fails: " + ", ".join(esc(t) for t in fl) + " (the expectation is right, HLC is wrong)"
    against, issues = [], []
    for b, ps in BUGS.items():
        if name in ps: issues.append(b)
    if name in TEST1:
        against.append("%s skipped unconditionally although the check needs the elaborated model (TEST-1)" % ", ".join(esc(t) for t in TEST1[name]))
        issues.append("TEST-1")
    if name in STALE:
        against.append("The header lists %s as skipped, but the case ran and passed (TEST-2)" % esc(STALE[name]))
        issues.append("TEST-2")
    if name == "25.6--if_specify_ref_terminal_err":
        against.append("ReportsIllegalSpecifyTerminal expects a different message identifier than the one HLC uses for a modport ref terminal; the log shows the same text for both forms (OBS-6)")
        issues.append("OBS-6")
    ms, col4 = msgs(name)
    # observations
    errpos = set(re.findall(r"\[ERR:\w+\] (\d+):\d+", " ".join(ms)))
    for m in ms:
        mm = re.match(r"\[WRN:DV8514\] (\d+):\d+", m)
        if mm:
            o = "OBS-2" if mm.group(1) not in errpos else "OBS-1"
            if name in ("25.8--if_err_subroutines_params", "25.10--if_hier_undeclared_member_err", "25.10--if_modport_hides_member_err"): o = None
            if o and o not in issues: issues.append(o)
        if "DV8501" in m or "DV8504" in m:
            if "BUG-2" not in issues and "OBS-3" not in issues: issues.append("OBS-3")
        if "DL2516" in m and "BUG-6" not in issues and "OBS-3" not in issues: issues.append("OBS-3")
        if "PA5508" in m and re.match(r"\[SNT:PA5508\] \d+: ", m) and "OBS-4" not in issues: issues.append("OBS-4")
        if "CP5815" in m and "OBS-5" not in issues: issues.append("OBS-5")
        if "CP5810" in m and "OBS-7" not in issues: issues.append("OBS-7")
    if name == "25.8--if_param_in_port_header_err": issues.append("OBS-8")
    col3 = " • ".join(against) if against else "none"
    def key(i):
        k, n = i.split("-"); return ({"BUG": 0, "TEST": 1, "OBS": 2}[k], int(n))
    col5 = " ".join("• " + i for i in sorted(dict.fromkeys(issues), key=key)) if issues else "none"
    rows.append("| %s | %s | %s | %s | %s |" % (head, col2, col3, col4, col5))
MAP = {"OBS-3": "OBS-1", "OBS-4": "OBS-2", "OBS-5": "OBS-3", "OBS-2": "OBS-4", "OBS-7": "OBS-5", "OBS-1": "OBS-6", "OBS-6": "OBS-7", "OBS-8": "OBS-8"}
def remap(l):
    l = re.sub(r"OBS-\d", lambda m: "@" + MAP[m.group(0)], l)
    return l.replace("@", "")
def sortobs(l):
    cells = l.split(" | ")
    last = cells[-1]
    ids = re.findall(r"(BUG|TEST|OBS)-(\d+)", last)
    ids = sorted(dict.fromkeys(ids), key=lambda t: ({"BUG": 0, "TEST": 1, "OBS": 2}[t[0]], int(t[1])))
    if ids: cells[-1] = " ".join("- %s-%s" % t for t in ids).replace("- ", "\u2022 ") + " |"
    return " | ".join(cells)
rows = [sortobs(remap(r)) for r in rows]
open(E + "state/s2_rows.md", "w", encoding="utf-8").write("\n".join(rows) + "\n")
print(len(rows), sum(len(v) for v in by.values()))
