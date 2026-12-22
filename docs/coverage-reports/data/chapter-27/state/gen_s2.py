import json, re, sys, collections
sys.stdout.reconfigure(encoding="utf-8")
E = "D:/Apotelle/davtests/out/coverage-report/chapter-27/"
RUN = E + "runs/20261218-194208/"
cases = json.load(open(RUN + "cases.json", encoding="utf-8"))
by = collections.defaultdict(list)
for c in cases:
    by[c["program"]].append(c)
sk = {}
order = []
for l in open(RUN + "skeleton.md", encoding="utf-8"):
    m = re.match(r"\| (\S+) · (.*?) \| \? \| \? \| (.*) \| \? \|$", l.rstrip("\n"))
    if m:
        order.append(m.group(1)); sk[m.group(1)] = (m.group(2), m.group(3))
def esc(s): return s.replace("_", "\\_")
def src(name):
    d = {}
    inside = False
    for l in open(E + "inventory/" + name + ".txt", encoding="utf-8"):
        if l.startswith("SV "): inside = True; continue
        if l.startswith("HDR:"): break
        if inside:
            m = re.match(r"\s*(\d+)\| (.*)", l.rstrip("\n"))
            if m: d[int(m.group(1))] = m.group(2).strip()
    return d
# key fixture lines per program
K = {}
def k(n, *ls): K[n] = ls
k("27.2--gen_block_decl_items", 24, 33, 36, 50); k("27.2--gen_block_items", 27, 36, 37)
k("27.2--gen_block_param_localparam", 24, 25, 28, 29); k("27.2--gen_block_port_decl_err", 26)
k("27.2--gen_block_specify_err", 27); k("27.2--gen_block_specparam_err", 26)
k("27.2--gen_in_checker", 28, 31); k("27.2--gen_in_interface", 25, 29); k("27.2--gen_in_program", 24, 27, 31)
k("27.2--gen_interface_modport_err", 27); k("27.3--gen_block_upward_ref", 29, 31, 32)
k("27.3--gen_region_in_block_err", 26); k("27.3--gen_region_nested_err", 26); k("27.3--gen_region_no_endgenerate_err", 25)
k("27.3--gen_region_optional", 25, 26, 37); k("27.3--gen_scheme_constant", 28, 31)
k("27.3--gen_scheme_nonconst_err", 26, 29); k("27.3--gen_scheme_sysfunc", 25, 28)
k("27.4--gen_for_adder_2d_net", 30, 35); k("27.4--gen_for_adder_local_nets", 35, 36)
k("27.4--gen_for_assign_localparam_err", 26, 27); k("27.4--gen_for_chain_ref", 24, 30, 33)
k("27.4--gen_for_dependent_bound", 25, 26); k("27.4--gen_for_genvar_in_block", 25, 26)
k("27.4--gen_for_genvar_in_scheme", 25, 26); k("27.4--gen_for_genvar_ref_outside_err", 27, 29)
k("27.4--gen_for_genvar_sequential_reuse", 25, 28); k("27.4--gen_for_genvar_undeclared_err", 25)
k("27.4--gen_for_genvar_x_err", 26); k("27.4--gen_for_gray2bin", 30, 31); k("27.4--gen_for_hier_ref", 25, 29)
k("27.4--gen_for_implicit_localparam", 26, 27, 28, 31); k("27.4--gen_for_index_not_genvar_err", 25, 26)
k("27.4--gen_for_init_inc_mismatch_err", 26); k("27.4--gen_for_init_nonconst_err", 26, 27)
k("27.4--gen_for_init_self_ref_err", 26); k("27.4--gen_for_iteration_forms", 25, 27, 29)
k("27.4--gen_for_multilevel", 32, 34, 40, 41); k("27.4--gen_for_name_conflict_array_err", 27, 30)
k("27.4--gen_for_name_conflict_var_err", 26, 28); k("27.4--gen_for_nested_same_genvar_err", 27, 28)
k("27.4--gen_for_nonterminating_err", 26); k("27.4--gen_for_sparse", 25, 29)
k("27.4--gen_for_unnamed_hier_ref_err", 26, 29); k("27.4--gen_for_unnamed_single_item", 25, 26)
k("27.5--gen_begin_end_not_direct", 25, 26); k("27.5--gen_case_adder", 31, 35, 38)
k("27.5--gen_case_in_case", 24, 26, 39); k("27.5--gen_case_no_default", 24, 25)
k("27.5--gen_cond_hier_ref", 24, 27, 31); k("27.5--gen_cond_loop_inside", 24, 29)
k("27.5--gen_cond_name_other_construct_err", 25, 28); k("27.5--gen_cond_name_vs_decl_err", 25, 26)
k("27.5--gen_cond_unnamed_hier_ref_err", 25, 29); k("27.5--gen_direct_nesting_name_err", 25, 26, 27)
k("27.5--gen_else_if_chain", 24, 27, 33); k("27.5--gen_if_dangling_else", 24, 25, 28)
k("27.5--gen_if_else_if_case", 27, 28, 38, 39); k("27.5--gen_if_multiplier", 41, 44)
k("27.5--gen_loop_not_direct", 24, 25, 26); k("27.5--gen_recursive_instance", 24, 25, 30)
k("27.6--gen_external_names", 27, 30, 33, 37, 40); k("27.6--gen_external_names_case", 24, 25, 30)
k("27.6--gen_external_names_conflict", 24, 25); k("27.6--gen_external_names_two_zeros", 24, 25, 26)
ISS = {  # program -> known issues
 "27.2--gen_block_decl_items": ["BUG-1"], "27.2--gen_interface_modport_err": ["BUG-2", "TEST-2"],
 "27.2--gen_in_checker": ["TEST-2"], "27.2--gen_in_interface": ["TEST-2"],
 "27.2--gen_in_program": ["BUG-19", "TEST-1"], "27.2--gen_block_port_decl_err": ["OBS-2"],
 "27.2--gen_block_specify_err": ["OBS-2", "OBS-3"], "27.2--gen_block_specparam_err": ["OBS-2"],
 "27.3--gen_region_no_endgenerate_err": ["OBS-2"],
 "27.3--gen_region_in_block_err": ["BUG-3"], "27.3--gen_region_nested_err": ["BUG-4"],
 "27.3--gen_scheme_nonconst_err": ["BUG-5"], "27.4--gen_for_init_nonconst_err": ["BUG-5"],
 "27.4--gen_for_assign_localparam_err": ["BUG-6"], "27.4--gen_for_chain_ref": ["BUG-7"],
 "27.4--gen_for_dependent_bound": ["BUG-7"], "27.4--gen_for_gray2bin": ["BUG-7"],
 "27.4--gen_for_implicit_localparam": ["BUG-7"], "27.4--gen_for_genvar_ref_outside_err": ["BUG-8"],
 "27.4--gen_for_index_not_genvar_err": ["BUG-9"], "27.4--gen_for_init_inc_mismatch_err": ["BUG-10"],
 "27.4--gen_for_init_self_ref_err": ["BUG-11"], "27.4--gen_for_name_conflict_array_err": ["BUG-12"],
 "27.4--gen_for_name_conflict_var_err": ["BUG-13"], "27.4--gen_for_nested_same_genvar_err": ["BUG-14"],
 "27.4--gen_for_unnamed_hier_ref_err": ["OBS-1", "TEST-3"], "27.4--gen_for_genvar_undeclared_err": ["OBS-4"],
 "27.5--gen_case_in_case": ["BUG-15"], "27.5--gen_cond_name_other_construct_err": ["BUG-16"],
 "27.5--gen_cond_name_vs_decl_err": ["BUG-17"], "27.5--gen_direct_nesting_name_err": ["BUG-18"],
 "27.5--gen_cond_unnamed_hier_ref_err": ["OBS-1", "TEST-3"],
 "27.5--gen_case_adder": ["OBS-3"], "27.5--gen_if_multiplier": ["OBS-3"],
}
MAP = {1:1,2:2,3:4,4:5,5:6,6:7,7:8,8:9,9:10,10:11,11:12,12:13,13:14,14:15,15:16,16:17,17:18,18:19,19:20}
for _k, _v in ISS.items():
    ISS[_k] = ["BUG-%d" % MAP[int(i[4:])] if i.startswith("BUG-") else ("OBS-%d" % {1:4,2:1,3:2,4:3}[int(i[4:])] if i.startswith("OBS-") else i) for i in _v]
AGAINST = {
 "27.2--gen_in_program": "The program cannot be built: the test calls `getGenStmts()` on a program (lines 82-84, 106-108, 124-126 and 154), and the model's Program class has no such member (TEST-1)",
 "27.2--gen_in_checker": "The program is tagged 27.2, but footnote 35 it asserts is part of Syntax 27-1 in 27.3 (TEST-2)",
 "27.2--gen_in_interface": "The program is tagged 27.2, but footnote 35 it asserts is part of Syntax 27-1 in 27.3 (TEST-2)",
 "27.2--gen_interface_modport_err": "The program is tagged 27.2, but the rule it tests, footnote 35 of Syntax 27-1, is in 27.3 (TEST-2)",
 "27.4--gen_for_unnamed_hier_ref_err": "ReportsError expects an error for `genblk1[0].v` from outside the block; 27.4 says only that the declarations of an unnamed block “cannot be referenced using hierarchical names” (interpretation, TEST-3)",
 "27.5--gen_cond_unnamed_hier_ref_err": "ReportsError expects an error for `genblk1.v` from outside the block; 27.5 says only that the declarations of an unnamed block “cannot be referenced using hierarchical names” (interpretation, TEST-3)",
}
BUGSK = {}
for pr, ids in ISS.items():
    for i in ids:
        if i.startswith("BUG"): BUGSK[pr] = i
def msgs(raw):
    if raw == "none": return "none"
    out = []
    for m in raw.split(" • "):
        m = m.strip()
        if m.startswith("`") and m.endswith("`"): m = m[1:-1]
        mm = re.match(r"(.*?expecting \{(?:[^,]*, ){3})", m)
        if mm and "PA5508" in m:
            out.append("`%s` (rest of the token list cut)" % mm.group(1).rstrip())
        else:
            out.append("`%s`" % m)
    return " • ".join(out)
rows = []; tot = 0
for name in order:
    cnt, raw = sk[name]
    cs = by[name]
    head = "%s · %s" % (esc(name), cnt)
    s = src(name)
    fx = "; ".join("line %d `%s`" % (n, s[n].replace("|", "/")) for n in K[name]) if cs else "; ".join("line %d `%s`" % (n, s[n]) for n in K[name])
    if not cs:
        col2 = "Fixture: " + fx + " • Cases: none run (the program does not build)"
    else:
        passed = [c["test"] for c in cs if c["status"] == "PASS"]
        skipped = [c for c in cs if c["status"] == "SKIPPED"]
        failed = [c["test"] for c in cs if c["status"] == "FAIL"]
        shown = [t for t in passed if t not in ("CompilesWithoutErrors", "NoSyntaxErrors", "SourceIsModeled")]
        misc = [t for t in passed if t in ("CompilesWithoutErrors", "NoSyntaxErrors", "SourceIsModeled")]
        col2 = "Fixture: %s • Cases: %s" % (fx, ", ".join(esc(t) for t in shown[:8]) or "none besides the checks below")
        if len(shown) > 8: col2 += " and %d more" % (len(shown) - 8)
        if misc: col2 += " • %d %s on the error count, the syntax-error count or the module header" % (len(misc), "case" if len(misc) == 1 else "cases")
        if failed: col2 += " • FAILED: " + ", ".join(esc(t) for t in failed)
        for c in skipped:
            if "needs the elaborated model" in c["msg"]:
                col2 += " • Skipped, needs the elaborated model (UNVERIFIED): %s" % esc(c["test"])
            elif "UnnamedHierRef" in c["suite"]:
                col2 += " • Skipped, expects an error where HLC gives a warning (OBS-4, TEST-3): %s" % esc(c["test"])
            else:
                col2 += " • Skipped, waiting for an HLC fix (%s): %s" % (BUGSK[name], esc(c["test"]))
    tot += len(cs)
    col3 = AGAINST.get(name, "none")
    iss = ISS.get(name, [])
    col5 = " ".join("• " + i for i in iss) if iss else "none"
    rows.append("| %s | %s | %s | %s | %s |" % (head, col2, col3, msgs(raw), col5))
open(E + "state/s2_rows.md", "w", encoding="utf-8").write("\n".join(rows) + "\n")
print(len(rows), tot)
