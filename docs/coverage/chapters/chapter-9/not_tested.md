# Chapter 9: why 22 requirements stay "Not tested"

HLC is a compiler front end. It parses SystemVerilog, builds the design model and reports what the
standard makes illegal. It does not simulate. The davtests programs therefore check two things: the
model HLC builds, and the diagnostics HLC reports. A requirement that can only be observed while a
design runs has no compile-time result to assert, so it stays "Not tested".

Of the 22 chapter-9 requirements still "Not tested":

- 21 describe run-time behavior (section 1). No front-end test can assert them. Whether they should
  be shown as "Not applicable" instead is a reporting decision; they are not gaps in the test suite.
- 1 could be checked at compile time but needs new work in HLC (section 2).

Where the compile-time side of a run-time rule can be checked (the model keeps the statement order,
an initializer, an event control), the existing programs already check it; this is noted per row.

## 1. Run-time behavior (21)

Each row names the clause, what the standard requires, and why the requirement can only be
observed in simulation.

| # | Clause | Requirement | Why it cannot be tested at compile time |
|---|---|---|---|
| 1 | 9.2 | An always procedure executes repeatedly until the simulation ends; there is no implied order between initial and always procedures. | Repetition and execution order exist only while the design runs. The model holds each procedure and its statement; both are checked in the 9.2.x programs. |
| 2 | 9.2.1 | An initial procedure executes once and its activity ceases when the statement finishes. | How many times a procedure runs is a simulation property. |
| 3 | 9.2.2.2 | always_comb is triggered once at time zero, after all initial and always procedures have started. | Time zero and the start order of procedures are scheduling facts. |
| 4 | 9.2.3 | Final procedures execute in an arbitrary order; no scheduled event runs after them; $finish in a final procedure ends simulation at once. | End-of-simulation order and event scheduling. The compile-time rule of 9.2.3 (no timing control in final) is checked in illegal_process_rules. |
| 5 | 9.3 | Statements of a sequential block execute in order; those of a parallel block execute concurrently. | Execution order. The model keeps the statements in source order, which 9.3.1--sequential_block checks. |
| 6 | 9.3.1 | Statements execute in sequence; each delay is relative to the previous statement; control leaves after the last one. | Simulation time and control flow. |
| 7 | 9.3.2 | Statements of a fork execute concurrently; delays are relative to entering the block; join, join_any and join_none decide when the parent resumes (Table 9-1); spawned processes start when the parent blocks or ends. | Process scheduling. The join kind is in the model and is checked by the 9.3.2 programs. |
| 8 | 9.3.2 | Variables declared in a fork are initialized whenever execution enters the block, before any process is spawned. | When an initializer is evaluated is run-time behavior. The initializer itself is in the model (9.7--process_cls_await, legal_process_forms). |
| 9 | 9.3.3 | Execution does not continue after a block until the block's finish time is reached. | Simulation time. |
| 10 | 9.4.1 | A statement is delayed by the given delay; an unknown or high-impedance delay is zero; a negative delay is read as an unsigned time. | The delay value is evaluated, and applied, while the design runs; the delay expression itself is in the model (9.4.1 programs). |
| 11 | 9.4.2 | An edge is detected only on the least significant bit; no event without a change of the result (Table 9-2). | Value changes happen only in simulation. Five existing cases are skipped for this reason. |
| 12 | 9.4.2 | Changing an object member, an aggregate element or the size of a dynamic array referenced by a method or function re-evaluates the event expression. | Re-evaluation on a value change is a simulation event. |
| 13 | 9.4.2.3 | The event expression triggers only if the expression after iff is true. | The iff condition is evaluated at run time. Its presence in the model is checked (9.4.2.3--event_conditional). |
| 14 | 9.4.2.4 | The process executing an event control on a sequence blocks until the sequence reaches its end point. | Blocking and sequence matching happen at run time. The compile-time rules of 9.4.2.4 (binding, automatic arguments) are checked. |
| 15 | 9.4.3 | wait evaluates its condition and blocks until it is true. | Blocking on a condition is run-time behavior. |
| 16 | 9.4.5 | The right-hand side of an intra-assignment delay is evaluated before the delay; a repeat event control waits for a number of events. | When a value is sampled and how many events pass are simulation facts. The 9.4.5 programs check the model of these assignments. |
| 17 | 9.6.1 | wait fork blocks until all immediate child processes end. | Process lifetime. |
| 18 | 9.6.2 | disable terminates the activity of a task or a named block, including nested and repeated task enables. | Terminating activity is run-time behavior. What a disable may name is a compile-time rule and is checked (illegal_process_rules, illegal_block_label). |
| 19 | 9.6.3 | disable fork ends only the processes spawned by the calling thread and their descendants. | Which processes exist, and who spawned them, is known only at run time. |
| 20 | 9.7 | It is an error to call await on the current process, and for a function to call suspend on the current process. | Which process is "current" is a run-time fact: the same call can be legal or illegal depending on which process executes it. Only the literal form process::self().await() could be flagged statically; the rule in general cannot. |
| 21 | 9.7 | kill, await, suspend and resume semantics; the methods apply only to processes created by an initial procedure, an always procedure or a fork. | Process states and how a process was created exist only in simulation. |

## 2. Testable, but HLC has no check yet (1)

| # | Clause | Requirement | What is missing |
|---|---|---|---|
| 22 | 9.2.2.2.1 | always_comb has an inferred sensitivity list: the longest static prefix of every expression read in the procedure, with the exceptions a) to c). | Nothing in the design model holds an inferred sensitivity list, so there is nothing for a test to read. It needs a model extension (a relation from the procedure to the expressions it is sensitive to) and the code that computes it. Until then the requirement cannot be asserted. |

## 3. Summary

- 21 requirements are run-time semantics; a front end cannot observe them. Their compile-time
  counterparts are already asserted where they exist.
- 1 needs new work in HLC: an inferred sensitivity list in the model (9.2.2.2.1). It can get a
  test once that work exists.
- The latch warning of 9.2.2.2 (a variable not assigned on every path through an always_comb
  procedure) is reported and tested, so it is no longer in this list.
