import json, re, sys, collections
sys.stdout.reconfigure(encoding="utf-8")
E = "D:/Apotelle/davtests/out/coverage-report/chapter-23/"
RUN = E + "runs/20261218-183440/"
cases = json.load(open(RUN + "cases.json", encoding="utf-8"))
order, skel = [], {}
for line in open(RUN + "skeleton.md", encoding="utf-8"):
    m = re.match(r"\| (\S+) · (\d+)/(\d+)(, \d+ skipped)? \| \? \| \? \| (.*) \| \? \|$", line.rstrip("\n"))
    if m:
        order.append(m.group(1))
        skel[m.group(1)] = (int(m.group(2)), int(m.group(3)), m.group(4) or "", m.group(5))
bycase = collections.defaultdict(list)
for c in cases:
    bycase[c["program"]].append(c)


def esc(s):
    return s.replace("_", "\\_")


def fixture(name):
    lines, inside = [], False
    for l in open(E + "inventory/" + name + ".txt", encoding="utf-8"):
        if l.startswith("SV "):
            inside = True
            continue
        if l.startswith("HDR:"):
            break
        if inside:
            m = re.match(r"\s*(\d+)\| (.*)", l.rstrip("\n"))
            if m:
                lines.append((int(m.group(1)), m.group(2)))
    return lines


def key_lines(lines):
    out = []
    for n, t in lines:
        s = t.strip()
        if "|" in s or "`" in s:
            continue
        if re.match(r"(extern |macromodule |module |interface |primitive |program |checker |bind |package |`default_nettype)", s):
            out.append((n, s[:66]))
    return out[:2]


def cut_tokens(m):
    toks = m.group(1).split(", ")
    return "expecting {" + ", ".join(toks[:5]) + ", [token list cut]}"


def msgs(sk):
    parts = sk.split(" • ")
    res = []
    for p in parts:
        p = re.sub(r"expecting \{([^}]*)\}", cut_tokens, p)
        res.append(p)
    return " • ".join(res)


SCAFF = re.compile(r"^(CompilesWithoutErrors|CompilesWithNoErrors|ModuleIsAccepted|BothAreAccepted|BothModulesAreAccepted|"
                   r"LegalLinesAreAccepted|NoErrorAfter\w+|Module\w+IsDeclared)$")
# col3 and col5 per program
A3 = {}
A5 = {}
GATED = {
    "default_value_input_variable": "InstanceUReceivesTheDefault",
    "default_value_scope": "InstancesReceiveDatainValues",
    "parameter_port_type_parameter": "PortAWithTheDefaultT",
    "parameter_port_typed": "PortAIsNBitsWide",
    "parameterized_ansi": "WidthsWithTheDefaults",
    "parameterized_localparam": "WidthsWithTheDefaults",
    "parameterized_non_ansi": "WidthsWithTheDefaults",
    "items_generate": "GenerateBlocksAfterElaboration",
    "items_instances": "InstancesAfterElaboration",
}
for n, t in GATED.items():
    A3[n] = ["Skipped: %s checks a value of an instance and runs only on an elaborated model (gated on getElaborated); no run produced one, so it is UNVERIFIED" % t]
UNCOND = {
    "header_wildcard_ports": ("OneDefinitionOfModuleM, PortAIsInput and PortBIsOutput call GTEST_SKIP() unconditionally (the real assertions stay below the skip): the extern declaration is built as a second module and `module m(.*)` takes no ports", ["BUG-12", "TEST-1"]),
    "port_event": ("CompilesWithoutErrors and PortEIsAnEventInput call GTEST_SKIP() unconditionally: `input event e` is a syntax error", ["BUG-1", "TEST-1"]),
    "non_ansi_range_mismatch": ("IllegalCodeIsAnError calls GTEST_SKIP() unconditionally and holds no assertion: HLC reports nothing for the differing ranges", ["BUG-2", "TEST-1"]),
    "default_value_unpacked_illegal": ("IllegalCodeIsAnError calls GTEST_SKIP() unconditionally: HLC reports nothing for a default on an unpacked array port (reading of 23.2.2.4 is an interpretation)", ["BUG-3", "TEST-1"]),
    "items_clocking_assertions": ("OneAssertion calls GTEST_SKIP() unconditionally: it expects the assertion through the module's assertion relation, which is empty; HLC gives it through the concurrent assertions", ["OBS-2", "TEST-1"]),
    "items_specify": ("SpecparamsTRiseAndTFall and PathDelayUsesTheSpecparams call GTEST_SKIP() unconditionally: tFall declared inside the specify block is not among the module's specparams, and the names in the path delay are unbound", ["BUG-23", "TEST-1"]),
    "top_level_none_illegal": ("DesignWithoutTopLevelModuleIsAnError calls GTEST_SKIP() unconditionally and expects an error for the missing top-level module; HLC reports a warning (and a separate error for the instantiation loop)", ["BUG-4", "OBS-4", "TEST-1"]),
    "no_parentheses_illegal": ("IllegalCodeIsAnError calls GTEST_SKIP() unconditionally: HLC accepts `empty_m u1;`", ["BUG-5", "TEST-1"]),
    "wildcard_twice_illegal": ("IllegalCodeIsAnError calls GTEST_SKIP() unconditionally: HLC accepts `.*` twice in one list", ["BUG-6", "TEST-1"]),
    "23.3.3.7.1--ic_err_unresolved": ("UnresolvedInterconnectIsRejected calls GTEST_SKIP() unconditionally, with no reason: HLC reports nothing for an interconnect net that meets only interconnect ports; a rule of the end of elaboration, so UNVERIFIED", ["TEST-1"]),
}
FIVE = {n: v[1] for n, v in UNCOND.items()}
for n, (txt, ids) in UNCOND.items():
    A3.setdefault(n, []).append("Skipped (TEST-1): " + txt)
# programs whose cases are gated on getElaborated() (many cases)
ELAB = {
    "root_path": (3, "the top-level instances and the paths A.B.C.x and `$root`"),
    "top_level_multiple": (5, "the top-level instances, instance M1 of mid and the path of L1"),
    "top_level_single": (5, "the one top-level instance, its name, its module and its net w"),
    "top_level_ungenerated_instance": (2, "which instances are top-level"),
    "forward_reference": (3, "the top-level instance, instance U1 and its port I"),
    "instance_array": (4, "the module array U, its size 4 and its four elements"),
    "multiple_instances": (3, "the top-level instance and the instances Ff1, Ff2 and Ff3"),
    "parameter_assignments": (4, "the parameter values W and D of each of the four instances"),
    "portless_parentheses": (3, "the top-level instance, instance U1 and its lack of ports"),
}
for n, (k, what) in ELAB.items():
    A3.setdefault(n, []).append("Skipped: %d cases on %s run only on an elaborated model (gated on getElaborated); no run produced one, so they are UNVERIFIED" % (k, what))
BUGS = {
    "header_ansi_basic": ["OBS-1"], "header_wildcard_ports": FIVE["header_wildcard_ports"],
}
ISS = collections.defaultdict(list)
for n, ids in FIVE.items():
    ISS[n] += ids
for n in ("items_instances", "illegal_bind"):
    ISS[n].append("OBS-3")
ISS["ports_on_portless_illegal"].append("OBS-5")
# against column extras
EXTRA3 = {
    "items_instances": "ProgramReportsObsoleteUsage asserts HLC's own warning about programs (CP5815), which is not a rule of the standard (OBS-3)",
    "illegal_bind": "ProgramReportsObsoleteUsage asserts HLC's own warning about programs (CP5815), which is not a rule of the standard (OBS-3)",
    "23.2.2--ic_err_port_declarations": "SignedPortUnsignedConnectionIsReported asserts HLC's own `[WRN:DL2514]` warning for a signed port with an unsigned connection; 23.3.3.8 states no diagnostic",
    "top_level_none_illegal": "NoTopLevelModuleIsReported passes on the warning EL6907 and the instantiation loop error; the case that expects an error is skipped",
}
rows = []
tot = 0
for name in order:
    cs = bycase[name]
    npass = sum(c["status"] == "PASS" for c in cs)
    nsk = sum(c["status"] == "SKIPPED" for c in cs)
    tot += len(cs)
    head = "%s · %d/%d%s" % (esc(name), npass, len(cs), (", %d skipped" % nsk) if nsk else "")
    kl = key_lines(fixture(name))
    fx = "; ".join("line %d `%s`" % (n, s) for n, s in kl)
    passed = [c["test"] for c in cs if c["status"] == "PASS"]
    scaff = [t for t in passed if SCAFF.match(t)]
    errc = [t for t in passed if t in ("CompilesWithoutErrors", "CompilesWithNoErrors")]
    shown = [t for t in passed if t not in scaff]
    col2 = "Fixture: %s" % fx if fx else "Fixture: see the .sv file"
    if shown:
        col2 += " • Cases: %s" % ", ".join(esc(t) for t in shown[:8])
        if len(shown) > 8:
            col2 += " and %d more on the same ports" % (len(shown) - 8)
    other = [t for t in scaff if t not in errc]
    if other:
        col2 += " • %d %s on the module declaration and the absence of errors after the checked line" % (len(other), "case" if len(other) == 1 else "cases")
    if errc:
        col2 += " • 1 case on the error count"
    c3 = list(A3.get(name, []))
    if name in EXTRA3:
        c3.insert(0, EXTRA3[name])
    col3 = " • ".join(c3) if c3 else "none"
    col4 = msgs(skel[name][3]) if skel[name][3] != "none" else "none"
    ids = list(ISS.get(name, []))
    if "CP5810" in skel[name][3]:
        ids.insert(0, "OBS-1")
    col5 = " ".join("• " + i for i in dict.fromkeys(ids)) if ids else "none"
    rows.append("| %s | %s | %s | %s | %s |" % (head, col2, col3, col4, col5))
print(len(rows), tot, file=sys.stderr)
open(E + "state/s2_rows.md", "w", encoding="utf-8").write("\n".join(rows) + "\n")
