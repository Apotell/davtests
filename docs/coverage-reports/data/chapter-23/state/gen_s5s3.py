import json, re, sys, collections
sys.stdout.reconfigure(encoding="utf-8")
E = "D:/Apotelle/davtests/out/coverage-report/chapter-23/"
RUN = E + "runs/20261218-183440/"
cases = json.load(open(RUN + "cases.json", encoding="utf-8"))
progs = {p["name"]: p["clause"] for p in json.load(open(E + "programs.json", encoding="utf-8"))}
cnt = collections.defaultdict(lambda: [set(), 0, 0, 0])
for c in cases:
    k = cnt[progs[c["program"]]]
    k[0].add(c["program"]); k[1] += 1
    k[2] += c["status"] == "PASS"; k[3] += c["status"] == "SKIPPED"


def esc(n):
    return n.replace("_", "\\_")


def res(cl):
    if cl not in cnt:
        return "No program is counted under %s." % cl
    p, n, ok, sk = cnt[cl]
    s = "%d %s, %d %s: %d PASS" % (len(p), "program" if len(p) == 1 else "programs", n, "case" if n == 1 else "cases", ok)
    s += ", %d SKIPPED." % sk if sk else "."
    return s


def T(*names):
    return ", ".join(esc(n) for n in names)


NS = "No program and no repro."
R = [
("23.1", "General", "none", "Introduction", "None", "Not applicable"),
("23.2", "Module definitions", T("23.2--macromodule-definition", "23.2--module-definition", "macromodule_keyword_basic", "module_keyword_basic"), "The module and macromodule definitions are built and bound.", "None", "Supported"),
("23.2.1", "Module header definition", "6 programs `header_*`", "ANSI and non-ANSI headers, the lifetime, the package import and the time units are modelled. `module m(.*)` takes no ports and the extern declaration becomes a second module (3 cases skipped). Repro r01: the import rule of footnote 1 is met by a syntax error", "BUG-12", "Partially supported"),
("23.2.2", "Port declarations", "7 programs: 3 `23.2.2--ic_*` and 4 `port_*`", "Variable, net, array, structure and interface ports and a module with 256 ports are modelled; interconnect ports are rejected where the standard says. `input event e` is a syntax error (2 cases skipped)", "BUG-1", "Partially supported"),
("23.2.2.1", "Non-ANSI style port declarations", "21 programs `non_ansi_*`", "Port expressions, empty ports, duplicates, undeclared ports, complete redeclaration and signedness are modelled or rejected. The range mismatch of two declarations of a port is not reported (1 case skipped; repro r03). Repro r02: a named connection to an implicit port is rejected", "BUG-2", "Partially supported"),
("23.2.2.2", "ANSI style list of port declarations", "10 programs: 9 `ansi_*` and generic\\_interface\\_non\\_ansi", "Mixed styles, ref and inout rules, initializers, redeclaration, explicit names and generic interface ports are modelled or rejected. Repro r04: a duplicate explicit port name is rejected", "None", "Supported"),
("23.2.2.3", "Rules for determining port kind, data type, and direction", "27 programs: 24 `port_rules_mh*`, `port_rules_default_nettype`, `port_rules_interconnect_inherited`, `inherited_direction`", "Every example port of the subclause has the kind, type, direction and signedness the rules give; mh4 is rejected", "None", "Supported"),
("23.2.2.4", "Default port values", "8 programs `default_value_*`", "Defaults on inout, ref, non-ANSI, interconnect and non-constant ports are rejected; the scope of the default is right. A default on an unpacked array port is accepted (1 case skipped; repro r06). The instance that receives a default needs the elaborated model (2 cases skipped)", "BUG-3", "Partially supported"),
("23.2.3", "Parameterized modules", "6 programs `parameter*`", "The three examples, the typed and type parameters and the empty list are modelled. The per-instance values need the elaborated model (5 cases skipped)", "None", "Supported"),
("23.2.4", "Module contents", "9 programs `items_*`, `timeunits_*` and `ansi_body_port_declaration_illegal`", "Module items are held; time unit repeats and mismatches and a port declaration in an ANSI body are rejected. 5 cases skipped (2 elaborated model, 3 gaps). The path delay in the specify block is unbound (repro r29)", "None; BUG-23 is found here but breaks 30.5", "Supported"),
("23.3", "Module instances (hierarchy)", "none", "Introduction", "None", "Not applicable"),
("23.3.1", "Top-level modules and `$root`", "5 programs `top_level_*` and `root_path`", "The modules that no instantiation names are found; the local path and `$root` path bind. The top-level instances need the elaborated model (15 cases skipped). A design without a top-level module: a warning with an instantiation loop error; nothing for a design with no module (repro r32)", "BUG-4", "Partially supported"),
("23.3.2", "Module instantiation syntax", "9 programs, among them forward\\_reference, instance\\_array, multiple\\_instances, parameter\\_assignments and wildcard\\_twice\\_illegal", "Forward reference, arrays, several instances, parameter assignments, portless parentheses, mixed connections and ports on a portless module are modelled or rejected. `empty_m u2;`, `.*` twice and a port connected twice are accepted (2 cases skipped; repros r10, r11, r12). 19 cases skipped: 17 elaborated model, 2 gaps", "BUG-5, BUG-6, BUG-7", "Partially supported"),
("23.3.2.1", "Connecting module instance ports by ordered list", "forward\\_reference, default\\_value\\_scope", "No program is counted under 23.3.2.1; ordered connections are bound in programs of 23.3.2 and 23.2.2.4. Repro r13: too many connections are rejected, a blank connection is accepted", "None", "Supported"),
("23.3.2.2", "Connecting module instance ports by name", "multiple\\_instances, instance\\_array", "No program is counted under 23.3.2.2; named connections are bound in programs of 23.3.2. Repro r12: an unknown port is rejected; the same port connected twice is accepted", "BUG-7", "Partially supported"),
("23.3.2.3", "Connecting module instance using implicit named port connections (.name)", "23.3.3.7.1--ic\\_port\\_connection\\_styles", "No program is counted under 23.3.2.3; `.name` binds in a program of 23.3.3.7.1. Repro r07: a name that does not exist is rejected. Repro r08: a type of another width is accepted", "BUG-8", "Partially supported"),
("23.3.2.4", "Connecting module instances using wildcard named port connections (.*)", "23.3.3.7.1--ic\\_port\\_connection\\_styles", "No program is counted under 23.3.2.4; `.*` binds in a program of 23.3.3.7.1. Repro r08: `.*` with a type of another width is accepted", "BUG-8", "Partially supported"),
("23.3.3", "Port connection rules", "23.3.3--ic\\_err\\_variable\\_connections", "1 program, 7 cases: 7 PASS. The interconnect and inout rules are asserted under 23.3.3.2 and 23.3.3.3; the general rule is run-time", "None", "Not tested"),
("23.3.3.1", "Port coercion", "none", "No program is counted under 23.3.3.1. Repro r17: no warning when an input is assigned (OBS-7)", "None", "Not tested"),
("23.3.3.2", "Port connection rules for variables", "non\\_ansi\\_mixed\\_direction\\_write, 23.3.3--ic\\_err\\_variable\\_connections, ansi\\_inout\\_variable", "No program is counted under 23.3.3.2; an assignment to an input variable and a variable on an inout port are rejected. Repro r14: assignments to a variable connected to an output and a ref port of another type are accepted", "BUG-9, BUG-10", "Partially supported"),
("23.3.3.3", "Port connection rules for nets with built-in net types", "23.3.3--ic\\_err\\_variable\\_connections", "No program is counted under 23.3.3.3; a variable on an inout port is rejected. The rest is run time", "None", "Supported"),
("23.3.3.4", "Port connection rules for interfaces", "23.3.3.4--if\\_err\\_module\\_port\\_connections", "1 program, 6 cases: 6 PASS. Unconnected, empty, wrong-type and non-interface connections are rejected", "None", "Supported"),
("23.3.3.5", "Unpacked array ports and arrays of instances", "none", "No program is counted under 23.3.3.5. Repro r15: sizes, dimension counts and bit counts that do not match are accepted", "BUG-11", "Not supported"),
("23.3.3.6", "Single source nets (uwire)", "none", "No program is counted under 23.3.3.6. " + NS, "None", "Not tested"),
("23.3.3.7", "Port connections with dissimilar net types (net and port collapsing)", "none", "No program is counted under 23.3.3.7. Repro r16: no warning for a wor net on a wand port; Table 23-1 cannot be read from the extracted text (OBS-8)", "None", "UNVERIFIED"),
("23.3.3.7.1", "Port connections with interconnect net types", T("23.3.3.7.1--ic_err_unresolved", "23.3.3.7.1--ic_merge_net_types", "23.3.3.7.1--ic_port_connection_styles"), "3 programs, 12 cases: 11 PASS, 1 SKIPPED. The merged net types are right. The unresolved interconnect net at the end of elaboration is not reported in the default flow (1 case skipped; repro r33): UNVERIFIED", "None", "Supported"),
("23.3.3.7.2", "Terminal connections with interconnect net types", "23.3.3.7.2--ic\\_primitive\\_terminals", "1 program, 5 cases: 5 PASS. Gate and UDP terminals resolve to wire", "None", "Supported"),
("23.3.3.8", "Connecting signed values via ports", "none", "No program is counted under 23.3.3.8. Run-time rules", "None", "Not tested"),
("23.4", "Nested modules", "none", "No program is counted under 23.4. Repro r18: a nested module binds a name of its parent; the implicit instance needs the elaborated model", "None", "Not tested"),
("23.5", "Extern modules", "header\\_wildcard\\_ports", "No program is counted under 23.5; the program of 23.2.1 asserts the extern rules. Repro r09: the extern declaration is a second module, `.*` takes no ports and a mismatch is not reported", "BUG-12, BUG-13", "Not supported"),
("23.6", "Hierarchical names", "none", "No program is counted under 23.6. Repros r19 to r22: downward, absolute, `$root`, array and task names bind; names inside named blocks and function variables do not bind; a reference into a checker is accepted", "BUG-14, BUG-15", "Partially supported"),
("23.7", "Member selects and hierarchical names", "none", "No program is counted under 23.7. " + NS, "None", "Not tested"),
("23.7.1", "Names with package or class scope resolution operator prefixes", "none", "No program is counted under 23.7.1. " + NS, "None", "Not tested"),
("23.8", "Upwards name referencing", "none", "No program is counted under 23.8. Repro r24: an upward reference to a task or a function of the enclosing module does not bind (a legal call is an error); `top.v` binds. Repro r30: a bare variable of the parent is rejected", "BUG-16", "Partially supported"),
("23.8.1", "Task and function name resolution", "none", "No program is counted under 23.8.1. " + NS, "None", "Not tested"),
("23.9", "Scope rules", "none", "No program is counted under 23.9. Repro r23: a second variable of one name is rejected; a task named as a variable and a gate named as its output net are accepted", "BUG-17", "Partially supported"),
("23.10", "Overriding module parameters", "none", "No program is counted under 23.10. Repros r25 and r26: a local parameter can be overridden by name, by defparam and by a third ordered value; the type and range rules need the elaborated model", "BUG-19", "Partially supported"),
("23.10.1", "defparam statement", "none", "No program is counted under 23.10.1. Repro r26: a defparam whose right-hand side is a variable is accepted; a right-hand side that names another module's parameter is rejected. Repro r27: the generate rule needs the elaborated model", "BUG-18", "Partially supported"),
("23.10.2", "Module instance parameter value assignment", "none", "No program is counted under 23.10.2. Repro r31: mixing ordered and named assignments is a syntax error", "None", "Not tested"),
("23.10.2.1", "Parameter value assignment by ordered list", "parameter\\_assignments", "No program is counted under 23.10.2.1; the ordered assignment is held in a program of 23.3.2", "None", "Supported"),
("23.10.2.2", "Parameter value assignment by name", "parameter\\_assignments", "No program is counted under 23.10.2.2; the named and empty assignments are held in a program of 23.3.2. Repro r25: an unknown name gives only a warning, and a name assigned twice is accepted", "BUG-20, BUG-21", "Partially supported"),
("23.10.3", "Parameter dependence", "parameterized\\_localparam, parameter\\_port\\_type\\_parameter, parameter\\_port\\_typed", "No program is counted under 23.10.3; the dependent parameters and ports are bound in programs of 23.2.3. Overrides that make an assignment illegal need the elaborated model", "None", "Supported"),
("23.10.4", "Elaboration considerations", "none", "Introduction", "None", "Not applicable"),
("23.10.4.1", "Order of elaboration", "none", "No program is counted under 23.10.4.1. Elaboration rule", "None", "UNVERIFIED"),
("23.10.4.2", "Early resolution of hierarchical names", "none", "No program is counted under 23.10.4.2. Elaboration rule", "None", "UNVERIFIED"),
("23.11", "Binding auxiliary code to scopes or instances", "illegal\\_bind", "1 program, 5 cases: 5 PASS. A program as bind target and an instance name that clashes are rejected. Repro r28: a module bound into an interface is accepted", "BUG-22", "Partially supported"),
]
rows = []
st = collections.Counter()
for cl, feat, tests, result, bug, status in R:
    result = re.sub(r"^\d+ programs?, \d+ cases?: \d+ PASS(, \d+ SKIPPED)?\. ", "", result)
    if cl in cnt and not result.startswith("No program"):
        result = res(cl) + " " + result
    rows.append("| %s | %s | %s | %s | %s | %s |" % (cl, feat, tests, result, bug, status))
    st[status] += 1
print(len(R), st, file=sys.stderr)
open(E + "state/s5_rows.md", "w", encoding="utf-8").write("\n".join(rows) + "\n")

# ---- section 3
by = {}
tab = []
for l in open(RUN + "results.md", encoding="utf-8"):
    if re.match(r"\| 23\.[0-9.]+ \|", l) or l.startswith("| **Total"):
        c = [x.strip() for x in l.strip().strip("|").split("|")]
        tab.append("| %s | %s | %s | %s | %s | %s |" % tuple(c[:6]))
open(E + "state/s3_table.md", "w", encoding="utf-8").write("\n".join(tab) + "\n")

sk = [c for c in cases if c["status"] == "SKIPPED"]
UNC = {("header_wildcard_ports", "OneDefinitionOfModuleM"), ("header_wildcard_ports", "PortAIsInput"), ("header_wildcard_ports", "PortBIsOutput"),
       ("port_event", "CompilesWithoutErrors"), ("port_event", "PortEIsAnEventInput"), ("non_ansi_range_mismatch", "IllegalCodeIsAnError"),
       ("default_value_unpacked_illegal", "IllegalCodeIsAnError"), ("items_clocking_assertions", "OneAssertion"),
       ("items_specify", "SpecparamsTRiseAndTFall"), ("items_specify", "PathDelayUsesTheSpecparams"),
       ("top_level_none_illegal", "DesignWithoutTopLevelModuleIsAnError"), ("no_parentheses_illegal", "IllegalCodeIsAnError"),
       ("wildcard_twice_illegal", "IllegalCodeIsAnError"), ("23.3.3.7.1--ic_err_unresolved", "UnresolvedInterconnectIsRejected")}
WHAT = {
    "header_wildcard_ports": "BUG-12; TEST-1. r09 shows the extern declaration built as a second module",
    "port_event": "BUG-1; TEST-1. r05 shows the syntax errors",
    "non_ansi_range_mismatch": "BUG-2; TEST-1. r03 shows no message for three range mismatches",
    "default_value_unpacked_illegal": "BUG-3; TEST-1. r06 shows no message",
    "items_clocking_assertions": "OBS-2; TEST-1. The assertion is held, but under the concurrent assertions only",
    "items_specify": "BUG-23; TEST-1. r29 shows the two DV8514 warnings for the path delay",
    "top_level_none_illegal": "BUG-4; OBS-4; TEST-1. HLC prints EL6907 as a warning and EL6908 as an error for the loop",
    "no_parentheses_illegal": "BUG-5; TEST-1. r10 shows no message for `empty_m u2;`",
    "wildcard_twice_illegal": "BUG-6; TEST-1. r11 shows no message for `.*` twice",
    "23.3.3.7.1--ic_err_unresolved": "TEST-1; UNVERIFIED. r33 shows no message; the rule is about the end of elaboration",
}
t1 = []
gated = collections.OrderedDict()
for c in sk:
    p = c["program"]
    msg = c["msg"].split("\n", 1)[1].strip() if "\n" in c["msg"] else ""
    if (p, c["test"]) in UNC:
        if not msg:
            msg = "(no message)"
        msg = msg.replace("D:/Apotelle", "")
        t1.append("| %s | %s | `%s` | %s |" % (esc(p), c["test"], msg.replace("|", "/").replace("`", "'"), WHAT[p]))
    else:
        gated.setdefault(p, []).append(c["test"])
open(E + "state/s3_unc.md", "w", encoding="utf-8").write("\n".join(t1) + "\n")
g = []
for p, ts in gated.items():
    g.append("| %s | %d | %s |" % (esc(p), len(ts), ", ".join(ts)))
open(E + "state/s3_gated.md", "w", encoding="utf-8").write("\n".join(g) + "\n")
print(len(t1), sum(len(v) for v in gated.values()), len(gated), file=sys.stderr)
