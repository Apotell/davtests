import json, re, sys, collections
sys.stdout.reconfigure(encoding="utf-8")
E = "D:/Apotelle/davtests/out/coverage-report/chapter-20/"
cases = json.load(open(E + "runs/20261218-091157/cases.json", encoding="utf-8"))
progs = {p["name"]: p["clause"] for p in json.load(open(E + "programs.json", encoding="utf-8"))}
cnt = collections.defaultdict(lambda: [set(), 0, 0, 0])
for c in cases:
    k = cnt[progs[c["program"]]]
    k[0].add(c["program"]); k[1] += 1
    k[2] += c["status"] == "PASS"; k[3] += c["status"] == "SKIPPED"


def esc(n):
    return n.replace("_", "\\_")


def tests(cl, glob=None):
    ps = sorted(cnt[cl][0]) if cl in cnt else []
    if glob:
        return glob
    if not ps:
        return "none"
    if len(ps) <= 5:
        return ", ".join(esc(p) for p in ps)
    return "%d programs" % len(ps)


def res(cl):
    if cl not in cnt:
        return "No program is counted under %s." % cl
    p, n, ok, sk = cnt[cl]
    s = "%d %s, %d %s: %d PASS" % (len(p), "program" if len(p) == 1 else "programs", n, "case" if n == 1 else "cases", ok)
    s += ", %d SKIPPED." % sk if sk else "."
    return s


RT = "Run-time behaviour; HLC does not simulate"
R = [
("20.1", "General", None, "Informative", "None", "Not applicable"),
("20.2", "Simulation control system tasks", None, "`$stop`, `$finish` and `$exit` without arguments are modelled. Repro r01: the forms with an argument are accepted, and so are `$stop(1, 2)`, `$exit(1)` and `$finish(3)`. What the tasks do is run time", "BUG-1", "Partially supported"),
("20.3", "Simulation time system functions", None, "The three calls without arguments are modelled. Repro r02: `$time(1)` and `$realtime(t)` are accepted", "BUG-2", "Partially supported"),
("20.3.1", "`$time`", None, "Run time only", "None", "Not tested"),
("20.3.2", "`$stime`", None, "Run time only", "None", "Not tested"),
("20.3.3", "`$realtime`", None, "Run time only", "None", "Not tested"),
("20.4", "Timescale system tasks and system functions", None, "Informative introduction", "None", "Not applicable"),
("20.4.1", "Timescale retrieval system functions", None, "No test. Repro r03 and variants v1 and v5: every `$timeunit` and `$timeprecision` call is a syntax error", "BUG-3", "Not supported"),
("20.4.2", "`$printtimescale`", None, "The call without an argument and with a hierarchical name of an instance is modelled and bound. Repros r04 and r05: `$printtimescale($root)` is a syntax error, `$unit` is not bound, an undeclared name is reported, and a constant argument is accepted", "BUG-4, BUG-5", "Partially supported"),
("20.4.3", "`$timeformat`", None, "The four-argument call is modelled. Repro r06: units and precision out of the range 2 to -15, and three arguments, are accepted", "BUG-6", "Partially supported"),
("20.5", "Conversion functions", None, "The six conversion calls are modelled. Repro r07: the functions are accepted in constant expressions, and calls with two arguments or none are accepted too", "BUG-7", "Partially supported"),
("20.6", "Data query functions", None, "Informative introduction", "None", "Not applicable"),
("20.6.1", "Type name function", None, "Both forms are modelled. Repro r08: hierarchical names and elements of dynamic objects are accepted in elaboration-time constants", "BUG-8", "Partially supported"),
("20.6.2", "Expression size system function", None, "Both forms are modelled, and `$bits` of a type is accepted in a range. Repro r09: none of the four `$bits` errors is reported", "BUG-9", "Partially supported"),
("20.6.3", "Range system function", None, "A parameter argument is bound, and a variable is rejected; the constant 1 in the fixture and 3 in repro r10 are accepted, and the test holds the fixture's constant as legal", "BUG-10", "Partially supported"),
("20.7", "Array query functions", None, "The eight functions are modelled on a fixed-size array. Repro r11: a dynamically sized type identifier and non-constant arguments in constant expressions are accepted", "BUG-11", "Partially supported"),
("20.7.1", "Queries over multiple variable dimensions", None, "Repro r11: `$size(a, 2)` on a variable-sized dimension is accepted", "BUG-11", "Not supported"),
("20.8", "Math functions", None, "The programs that call math functions are counted under 20.8.1 and 20.8.2. Repro r12: the math functions are accepted in constant expressions", "None", "Not tested"),
("20.8.1", "Integer math functions", None, "The call with one argument is modelled. Repro r12: `$clog2()` is accepted", "BUG-12", "Partially supported"),
("20.8.2", "Real math functions", "`20.8--*` apart from 20.8--clog2 (9 programs)", "Nine of the 21 functions are tested and modelled; repro r12 shows the other 12 accepted and bound, and calls with the wrong number of arguments accepted", "BUG-12", "Partially supported"),
("20.9", "Bit vector system functions", None, "The five functions are modelled. Repro r13: a real argument and wrong argument counts are accepted", "BUG-13", "Partially supported"),
("20.10", "Severity system tasks", None, "The four tasks are modelled. Repro r14: `$fatal` without a finish number, or with 3, is accepted", "BUG-14", "Partially supported"),
("20.10.1", "Elaboration severity system tasks", None, "No test. Repro r15: the tasks are kept as module items and in a generate; a non-constant argument and the finish number 3 are accepted; their execution needs the elaborated model (UNVERIFIED)", "BUG-15", "Partially supported"),
("20.11", "Assertion control system tasks", None, "No test. Repro r16: the 13 tasks are accepted and bound; an assertion name as an argument is not bound and is reported as an undefined variable; `$assertcontrol` without arguments or with a string is accepted", "BUG-16, BUG-17", "Partially supported"),
("20.12", "Sampled value system functions", None, "Informative: a pointer to 16.9.3 and 16.9.4", "None", "Not applicable"),
("20.13", "Coverage system functions", None, "Informative: a pointer to 40.3.2 and 19.9", "None", "Not applicable"),
("20.14", "Probabilistic distribution functions", None, "The repeatable algorithm is run time", "None", "Not tested"),
("20.14.1", "`$random` function", None, "The call without a seed is modelled. Repro r17: a variable seed is bound, a constant or an expression is rejected, a real variable is accepted", "BUG-18", "Partially supported"),
("20.14.2", "Distribution functions", "`20.15--dist_*` (7 programs)", "The seven functions are modelled. Repro r18: wrong argument counts, a constant seed and arguments that are not greater than 0 are accepted", "BUG-19", "Partially supported"),
("20.15", "Stochastic analysis tasks and functions", None, "No test. Repro r19: the five calls are accepted and bound; calls with too few arguments are accepted too", "BUG-20", "Partially supported"),
("20.15.1", "`$q_initialize`", None, RT, "None", "Not tested"),
("20.15.2", "`$q_add`", None, RT, "None", "Not tested"),
("20.15.3", "`$q_remove`", None, RT, "None", "Not tested"),
("20.15.4", "`$q_full`", None, RT, "None", "Not tested"),
("20.15.5", "`$q_exam`", None, RT, "None", "Not tested"),
("20.15.6", "Status codes", None, RT, "None", "Not tested"),
("20.16", "Programmable logic array modeling system tasks", None, "No test. Repro r20: four PLA tasks are accepted and bound; nets as output terms are accepted", "BUG-21", "Partially supported"),
("20.16.1", "Array types", None, RT, "None", "Not tested"),
("20.16.2", "Array logic types", None, RT, "None", "Not tested"),
("20.16.3", "Logic array personality declaration and loading", None, "No test. Repro r20: a memory in descending order is accepted; loading is run time", "BUG-21", "Not supported"),
("20.16.4", "Logic array personality formats", None, RT, "None", "Not tested"),
("20.17", "Miscellaneous tasks and functions", None, "Informative introduction", "None", "Not applicable"),
("20.17.1", "`$system`", None, "No test. Repro r21: the task and function forms are accepted and bound", "None", "Not tested"),
("20.17.2", "`$stacktrace`", None, "No test. Repro r21: the task and function forms are accepted and bound", "None", "Not tested"),
]
out = ["## 5. Chapter summary table", "", "@INTRO@", "",
       "| Clause | Feature | Test(s) | Result | Bug ID | Customer-facing status |", "|---|---|---|---|---|---|"]
st = collections.Counter()
for cl, feat, glob, txt, bug, status in R:
    st[status] += 1
    t = tests(cl, glob)
    if txt in ("Informative", "Informative introduction") or txt.startswith("Informative:"):
        r = txt
    elif txt.startswith("No program is counted"):
        r = txt
    elif txt == "Run time only" and cl not in cnt:
        r = "No program is counted under %s. The value is run time" % cl
    else:
        r = res(cl) + " " + txt
    out.append("| %s | %s | %s | %s | %s | %s |" % (cl, feat, t, r, bug, status))
print(len(R), st, file=sys.stderr)
open(E + "state/s5.md", "w", encoding="utf-8").write("\n".join(out) + "\n")
