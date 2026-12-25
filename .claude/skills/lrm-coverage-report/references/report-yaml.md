# report.yaml: the chapter report

Each chapter's report is `docs/coverage/chapters/chapter-N/report.yaml` in the davtests checkout.
`docs/coverage/tools/covsite.py` turns it, with the exported run in `run/`, into the chapter page:

- the verdict's numbers, the scope table, the section 3 table, the failed and skipped tables
  (with their verbatim messages), the program column and HLC messages of section 2, the Result
  and Test(s) columns of section 5, and every status count, are **generated**: never write them;
- everything else is **written** here: what a test asserts, what HLC reports, statuses and
  findings.

Write for customers and engineers: plain sentences, exact quotes. Values are Markdown, one
paragraph each (table cells cannot hold line breaks or lists: separate items with ` &bull; `,
which renders as a bullet). Put
program names, globs, code and HLC messages in code spans. `BUG-n`, `TEST-n` and `OBS-n` in any
text become links. Every cell must stand on its own: never "Same", "As above".

**Quote every clause number** (`"6.10"`): bare, YAML reads it as the number 6.1.

## Top level

| Key | Required | What |
|---|---|---|
| `chapter` | yes | the chapter number (an integer) |
| `title` | yes | the clause title, as in the standard: `Data types` |
| `run` | yes | the stamp of the run the rows were judged against (`run/info.json`'s `stamp`). Set it after re-judging; `validate` refuses a chapter whose `run/` is newer |
| `lrm_pages` | yes | the clause's pages in IEEE 1800-2023: `88-145` |
| `build` | no | compiler and configuration: `CMake + Ninja, LLVM clang, RelWithDebInfo` |
| `verdict` | yes | the sentences only a reader can write: what the failures and skips are (HLC bug or test defect), and whether the pass rate overstates conformance. No counts |
| `clause_numbers` | no | when `clause_map.json` moves programs: which IEEE 1800-2017 numbers the programs use and where they are counted |
| `result_legend` | no | how many skips need a simulator, which are HLC bugs, which programs gate checks on `getElaborated()` |
| `build_and_run_note` | no | after the section 3 table: which passing cases lock in which bugs |
| `simulator_note` | no | the common skip message of the tests that need a simulator |
| `failure_note` | no | added to the section 4 intro |
| `summary_note` | no | added to the section 5 intro, for example a bug of another clause found by a test of this one |
| `hidden_messages` | no | message codes left out of section 2's HLC messages; default `[PA5506]` |

## `subclauses` (section 5, and the clause titles of section 3)

One entry per numbered subclause of the clause, informative ones included. Every subclause that a
program is counted under must be listed.

```yaml
subclauses:
  - clause: "6.5"
    title: Nets and variables
    status: Partially supported     # Supported | Partially supported | Not supported | Not tested | Not applicable | UNVERIFIED
    bugs: [BUG-1]                   # bugs that lower the status
    note: BUG-9 is found here but breaks 7.4.2   # optional
```

## `requirements` (section 1)

One entry per testable requirement, in clause order; group sentences that state one rule. A rule of
another clause that a chapter test asserts comes last, with `outside_clause: true`; it is not
counted among the clause's requirements.

```yaml
requirements:
  - clause: "5.7.1"
    requirement: Digits must be legal for the base, so `4af` is illegal
    asserted_by: [5.7.1--integers-unsized-illegal]    # at most 5 entries; a glob counts as one: ["7.11_*"]
    against:                                          # cases that expect the opposite: AGAINST THE STANDARD
      - program: 5.7.1--integers-unsized-illegal
        note: 2 cases expect a time constant, TEST-3
    asserted_note: 5.7.1--integers-sized (IllegalDigitIsReported, BaseMismatch); 5.7.2--real (shape only)   # optional
    hlc_reports: No diagnostic; `4af` becomes a time constant of value 4 (BUG-1)
    status: Not supported
    findings: [BUG-1, TEST-3]                         # optional
    outside_clause: false                             # optional
```

`asserted_note` is a list of segments separated by `;`. The page shows one line per test program,
`asserted_by` first, then the programs the note names:

- `program (Case1, Case2)`: the cases (the second name of their `TEST_F`, exactly as written) are
  linked to their lines in the program's test file and shown on the program's line, at most three
  and then "...". Name only cases of that program's test file.
- `program (other text)`: the text is added to the program's line; case names in it are linked.
- `program` alone: adds the program's line.
- Anything else (prose, several programs in one sentence) is shown as text below the programs.

Do not write `;` inside a segment. `validate` warns when a segment names a program the chapter does
not have, or a case its test file does not define (a test renamed or removed since).

`asserted_by: []` renders as "none". Run-time behaviour is Not tested with "Run time, out of scope"
under `hlc_reports`.

## `programs` (section 2)

One entry per program of `run/programs.json`, keyed by its full name. The count, the link to its
folder and HLC's messages come from `run/`.

```yaml
programs:
  "5.12-attributes-operator":
    asserts: "`b + (* mode = \"cla\" *) c`: the add operation's shape"
    against: RightOperandHasModeAttribute and ModeAttributeIsStringValued read the attribute from the operand `c`, not from the operation
    messages_note: optional comment after the messages
    findings: [BUG-6, TEST-6]
```

## `failed` and `skipped` (section 3)

Every case that did not pass, and every program that failed to build or crashed, needs an entry;
`validate` lists the missing ones. A case is `<program>::<Suite>.<Test>`; a program that failed to
build or crashed is its name alone. Remove an entry when its case passes.

```yaml
failed:
  - case: 6.19--enum_anon::EnumAnonTest.EnumBaseTypespecDefaultsToInt
    explanation: The fixture is `enum {a, b, c} val;`. HLC reports nothing ... A test defect (TEST-21).
skipped:
  - case: 6.12--real_bit_select::RealBitSelectTest.CompilerShouldRejectBitSelectOnRealVariableButDoesNot
    kind: hlc-bug        # hlc-bug | simulator | other
    explanation: "Still true: for `real a = 0.5; wire b; assign b = a[2];` HLC reports 0 errors (BUG-3)"
```

A `simulator` skip needs no explanation (`simulator_note` covers them all).

## `findings` (section 4)

BUG-n are numbered by the clause of the rule each breaks; TEST-n and OBS-n follow section 2's
program order. Numbers run 1..n without gaps.

```yaml
findings:
  - id: BUG-1
    title: Procedural assignment to a bit-select or part-select of a net is accepted   # the wrong behaviour, one line
    clause: "6.5"
    repro_id: r09_net_select       # its folder under repro/ (cov.py export copies it)
    repro: "`wire [31:0] a;` then `always @(posedge clk) a[3:0] = 4'h1;` (line 4). Control: `a = 23;` (line 3)"
    expected: '"A net cannot be procedurally assigned."'   # the standard, verbatim; "Interpretation: ..." when needed
    actual: "Line 3 only: `[ERR:DL2507] 3:25 Illegal lhs of type wire \"a\".` Nothing for line 4"
    component: Semantic checks     # Parser | Preprocessor | Semantic checks | Definition model | Elaborated model
    covered_by: No. New should-fail test needed
    locked_in_by: [6.20.2.1--parameter_unbounded]    # passing programs that assert the buggy behaviour
    unverified: false              # true: no log shows it yet; titled "UNVERIFIED, do not file yet"
    issue: 123                     # the davtests issue, once filed
    evidence: |                    # optional; Markdown with lists and code blocks
      - Test: ...
      - Dump excerpt:

      ```
      ...
      ```
  - id: TEST-1
    program: 5.7.1--integers-unsized-illegal    # a name, a glob, a list, or "-"
    case: TimeConstantExpected                  # optional
    defect: Two cases expect a time constant where the standard makes `4af` illegal
    fix: Expect a syntax error at 3:12
  - id: OBS-1
    program: 6.16--string
    observation: The message says "unsized" for a sized literal
```

`fixed` (refresh only) moves a bug that is no longer reproduced:

```yaml
fixed:
  - {id: BUG-4, title: ..., fixed_in: HLC 1.85, evidence: "repro r04 now prints `[ERR:...]`"}
```

## Sections 6 and 7

```yaml
not_checked:
  - {behavior: An unsized literal has size -1, where: 5.7.1 programs, why: A model convention that keeps the source information}
decisions:            # decisions of this chapter only; those of every chapter are in docs/coverage/shared.yaml
  - {topic: Implicit nets (6.10), decision: ..., effect: ...}
inputs_needed:
  - Should the definition model mark expanded declarations (OBS-6)?
interpretations:
  - {reading: "...", used_in: "6.20.2, BUG-12"}
```

## Public content

davtests is public; HLC and HLDB are private. Describe what HLC does, never how: no internal
class, pass or source file, no private repository or issue, no local path or working-copy name.
`validate` fails on the patterns of `docs/coverage/tools/private_terms.txt`. Quote the standard
briefly, with its clause number; never paste whole passages of it.
