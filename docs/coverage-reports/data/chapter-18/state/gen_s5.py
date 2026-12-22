import json, re, sys, collections
sys.stdout.reconfigure(encoding="utf-8")
E = "D:/Apotelle/davtests/out/coverage-report/chapter-18/"
cases = json.load(open(E + "runs/20261217-235139/cases.json"))
progs = {p["name"]: p["clause"] for p in json.load(open(E + "programs.json"))}
cnt = collections.defaultdict(lambda: [set(), 0, 0, 0])
for c in cases:
    k = cnt[progs[c["program"]]]
    k[0].add(c["program"]); k[1] += 1
    k[2] += c["status"] == "PASS"; k[3] += c["status"] == "SKIPPED"

def esc(n):
    return n.replace("_", "\\_")

def tests(cl, glob=None):
    ps = sorted(cnt[cl][0]) if cl in cnt else []
    if not ps:
        return "none"
    if glob:
        return glob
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

# clause, feature, glob for Test(s) or None, extra result text, bug ids, status
R = [
("18.1", "General", None, "Informative", "None", "Not applicable"),
("18.2", "Overview", None, "Informative", "None", "Not applicable"),
("18.3", "Concepts and usage", None, "Repro r02: 4-state operators and values in a constraint draw no error. The operand types and the solver rules are not checked (run time)", "BUG-1", "Not supported"),
("18.4", "Random variables", None, "The randc real case passes. Repro r01: randc on a handle, an unpacked struct, unions and packed members is rejected, as the LRM requires; r18: `rand randc` together is accepted", "BUG-2", "Partially supported"),
("18.4.1", "Rand modifier", None, "The rand qualifier is modelled; the value range is run time", "None", "Supported"),
("18.4.2", "Randc modifier", None, "The randc qualifier is modelled; the permutation is run time", "None", "Supported"),
("18.5", "Constraint blocks", None, "Repros r03, r04 and r09: duplicate names and `++`/`--` are rejected (OBS-3)", "None", "Supported"),
("18.5.1", "External constraint blocks", "`18.5.1--*` (6 programs), external\\_constraint\\_in\\_package", "Prototypes, external blocks, the missing explicit block (error) and the missing implicit block (warning) are right. Repro r03: a second external block is accepted", "BUG-3", "Partially supported"),
("18.5.2", "Constraint inheritance", "`18.5.2--constraint-inheritance_*` (2), `18.5.2--pure-constraint_*` (4)", "Inheritance and pure constraints in abstract classes are right. Repros r04, r05 and r15: the missing implementation and a pure constraint in a plain class are accepted, and `:initial`, `:extends` and `:final` are syntax errors", "BUG-4, BUG-5, BUG-6", "Partially supported"),
("18.5.3", "Distribution", "`18.5.3--set-membership_*` (2), `18.5.4--distribution_*` (3)", "Weights, inside and the randc rule are right. Repros r06 and r18: `default :/` is a syntax error, and a dist with no rand variable and real ranges with `:=` or no weight are accepted", "BUG-7, BUG-8, BUG-9", "Partially supported"),
("18.5.4", "Uniqueness constraints", "`18.5.5--uniqueness-constraints_*` (2 programs)", "The unique group and the randc rule (r18) are right; members of different types are accepted (r18)", "BUG-10", "Partially supported"),
("18.5.5", "Implication", "`18.5.6--implication_*` (2 programs)", "The implication is modelled", "None", "Supported"),
("18.5.6", "if-else constraints", "`18.5.7--if-else-constraints_*` (5 programs)", "Both branches and the else of a nested if are modelled", "None", "Supported"),
("18.5.7", "Iterative constraints", None, "Informative introduction", "None", "Not applicable"),
("18.5.7.1", "foreach iterative constraints", "`18.5.8.1--foreach-iterative-constraints_*` (2 programs)", "The foreach, its loop variable and body are modelled. Repro r07: too many loop variables and a loop variable named like the array are rejected", "None", "Supported"),
("18.5.7.2", "Array reduction iterative constraints", "`18.5.8.2--array-reduction-iterative-constraints_*` (2 programs)", "`B.sum()` is modelled with its return type", "None", "Supported"),
("18.5.8", "Global constraints", "`18.5.9--global-constraints_*` (2 programs)", "The reference through the rand handle binds; joint solving is run time", "None", "Supported"),
("18.5.9", "Variable ordering", "`18.5.10--variable-ordering_*` (2 programs)", "solve before and the randc rule are right, and r18 shows the rule against non-random variables; circular ordering is accepted (r18)", "BUG-11", "Partially supported"),
("18.5.10", "Static constraint blocks", "`18.5.11--static-constraint-blocks_*` (2 programs)", "The static qualifier is modelled. Repro r03: a prototype and block that differ in static are accepted; the footnote 11 rule cannot be checked (BUG-4)", "BUG-12, BUG-4", "Partially supported"),
("18.5.11", "Functions in constraints", "`18.5.12--functions-in-constraint_*` (2 programs)", "The function call is modelled. Repro r08: output and ref arguments are rightly rejected, but a legal const ref function is rejected too", "BUG-13", "Partially supported"),
("18.5.12", "Constraint guards", "`18.5.13--constraint-guards_*` (2 programs)", "The guard `if (next == null)` is modelled; evaluation is run time", "None", "Supported"),
("18.5.13", "Soft constraints", "`18.5.14--soft-constraints_*` (3 programs)", "Soft items are modelled, and soft on randc is rejected", "None", "Supported"),
("18.5.13.1", "Soft constraint priorities", "`18.5.14.1--soft-constraint-priorities_*` (5 programs)", "The soft constraints of base, derived and external blocks are modelled; priorities are run time", "None", "Supported"),
("18.5.13.2", "Disabling soft constraints", "`18.5.14.2--discarding-soft-constraints_*` (5 programs)", "`disable soft b;` is modelled; discarding is run time", "None", "Supported"),
("18.6", "Randomization methods", None, "Informative introduction", "None", "Not applicable"),
("18.6.1", "Randomize()", None, "The call `obj.randomize()` is modelled; the return value is run time", "None", "Supported"),
("18.6.2", "Pre_randomize() and post_randomize()", None, "The user methods are modelled as void functions", "None", "Supported"),
("18.6.3", "Behavior of randomization methods", "`18.6.3--behavior-of-randomization-methods_*` (6 programs)", "Overriding randomize() is rejected and static rand members are modelled; the run-time rules are not checked", "None", "Supported"),
("18.7", "Inline constraints--randomize() with", "`18.7--in-line-constraints--randomize_*` (7), `18.7.1--local-scope-resolution_*` (2)", "Name resolution in with blocks, restricted blocks and local:: are right. Repros r16 and r12: `this.` in a with block is rejected, and a scope randomize with an identifier list or null is accepted", "BUG-14, BUG-15", "Partially supported"),
("18.8", "Disabling random variables with rand_mode()", "`18.8--disabling-random-variables-with-rand_mode_*` (6 programs)", "Both forms are modelled as calls of the built-in function (r14), and overriding is rejected. Repro r11: rand\\_mode() on a non-random variable is accepted", "BUG-16", "Partially supported"),
("18.9", "Controlling constraints with constraint_mode()", None, "Both forms are modelled (r14), overriding is rejected, and r11 shows the error for an unknown constraint (OBS-4)", "None", "Supported"),
("18.10", "Dynamic constraint modification", None, "Only the class constraint is checked, not the inline dist", "None", "Not tested"),
("18.11", "Inline random variable control", None, "Only the class is checked, not the call `obj.randomize(v, w)`. Repro r10: an expression argument is rejected (OBS-5)", "None", "Not tested"),
("18.11.1", "Inline constraint checker", None, "Only the class is checked, not the call `obj.randomize(null)`", "None", "Not tested"),
("18.12", "Randomization of scope variables--std::randomize()", None, "The std::randomize call is not checked, and it is unbound under `-nobuiltin` (TEST-6); r12 binds it", "None", "Not tested"),
("18.12.1", "Adding constraints to scope variables--std::randomize() with", None, "The call is not checked, and it is unbound under `-nobuiltin` (TEST-6)", "None", "Not tested"),
("18.13", "Random number system functions and methods", None, "Informative introduction", "None", "Not applicable"),
("18.13.1", "$urandom", "`18.13.1--urandom_*` (4 programs)", "Only the method and its local are checked, not the `$urandom` call", "None", "Not tested"),
("18.13.2", "$urandom_range()", "`18.13.2--urandom_range_*` (4 programs)", "The call with two arguments and with one is modelled", "None", "Supported"),
("18.13.3", "srandom()", None, "The srandom calls bind to the built-in method", "None", "Supported"),
("18.13.4", "get_randstate()", None, "The call binds and its string result is assigned", "None", "Supported"),
("18.13.5", "set_randstate()", None, "The calls bind; the restored state is run time", "None", "Supported"),
("18.14", "Random stability", "`18.14--random-stability_*` (4 programs)", "The RNG calls are modelled; every value check is run time", "None", "Not tested"),
("18.14.1", "Random stability properties", None, "Run time only", "None", "Not tested"),
("18.14.2", "Thread stability", None, "The forked threads are modelled; seeding is run time", "None", "Not tested"),
("18.14.3", "Object stability", None, "The srandom calls bind; independence is run time", "None", "Not tested"),
("18.15", "Manually seeding randomize", None, "srandom in a constructor and outside the class binds to the built-in method", "None", "Supported"),
("18.16", "Random weighted case--randcase", "`18.16--random-weighted-case-randcase_*` (4 programs)", "The randcase with constant and expression weights is modelled", "None", "Supported"),
("18.17", "Random sequence generation--randsequence", "`18.17--random-sequence-generation-randsequence_*` (4 programs)", "Production names stay local, and undefined productions are reported", "None", "Supported"),
("18.17.1", "Random production weights", "`18.17.1--random-production-weights_*` (2 programs)", "Two weighted lists are modelled. Repro r19: a weighted list followed by an unweighted one is misread, and a negative weight is accepted", "BUG-17, BUG-18", "Partially supported"),
("18.17.2", "if-else production statements", "`18.17.2--if-else-production-statements_*` (4 programs)", "The if-else production is kept; the fixtures use the undeclared switch, which is reported as their tests expect", "None", "Supported"),
("18.17.3", "Case production statements", "`18.17.3--case-production-statements_*` (2 programs)", "The case production is kept. Repro r13: a second default is rejected (OBS-6)", "None", "Supported"),
("18.17.4", "Repeat production statements", "`18.17.4--repeat-production-statements_*` (2 programs)", "Repro r19: `repeat (-1)` is accepted; `repeat (2)` is accepted as it should be", "BUG-18", "Partially supported"),
("18.17.5", "Interleaving productions--rand join", "`18.17.5--interleaving-productions-rand-join_*` (4 programs)", "Repro r19: `rand join (2.0)` is accepted; `rand join (0.5)` is accepted as it should be", "BUG-18", "Partially supported"),
("18.17.6", "Aborting productions--break and return", "`18.17.6--aborting-productions-break-and-return_*` (4 programs)", "No case checks break or return; the fixtures draw the 6.21 error their tests expect", "None", "Not tested"),
("18.17.7", "Value passing between productions", "`18.17.7--value-passing-between-productions_*` (2 programs)", "Arguments and return values are not checked. Repro r19: a return without a value is rejected", "None", "Not tested"),
]
out = ["## 5. Chapter summary table", "", "@INTRO@", "",
       "| Clause | Feature | Test(s) | Result | Bug ID | Customer-facing status |", "|---|---|---|---|---|---|"]
st = collections.Counter()
for cl, feat, glob, txt, bug, status in R:
    st[status] += 1
    t = tests(cl, glob)
    r = res(cl) + " " + txt if txt not in ("Informative", "Informative introduction") else txt
    if txt == "Run time only" and cl not in cnt:
        r = "No program is counted under %s. Run time only" % cl
    out.append("| %s | %s | %s | %s | %s | %s |" % (cl, feat.replace("_", "\\_"), t, r, bug, status))
print(len(R), st, file=sys.stderr)
open(E + "state/s5.md", "w", encoding="utf-8").write("\n".join(out) + "\n")
