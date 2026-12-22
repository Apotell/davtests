## 6. What is NOT checked

The behaviours below are HLDB model conventions or out of scope, so no test and no finding treats them as failures.

| Behavior | Where seen | Why it is not a failure |
|---|---|---|
| Run-time behaviour: reactive-region scheduling, thread termination, the implicit `$finish`, static lifetime of program data, the effect of `$exit` | The 9 section 1 rows whose HLC column says run-time behaviour, in 24.3 to 24.7 | Only a simulator shows them; the tests check the definition model and HLC's diagnostics |
| A program instance is a RefInstance bound to a program, with each port connection a low and a high connection; a nested program is held under its module or interface | r27 dump lines 307-340; r01 dump lines 116 and 220 | This is how the HLDB model holds an instance and a nested program; no information is lost |
| `[NTE:CP5810] 28:67: Implicit port type (wire) for "data".` in r01 and `[NTE:CP5810] 13:19: Implicit port type (wire) for "pw2".` in r27 | r01 line 28, r27 line 13 | A note on the implicit net type of a port (`inout [7:0] data`, `output pw2`), not a clause 24 rule |
| The implicit instance of a nested or top-level program | Section 1, 24.3 | It exists only in the elaborated model; the row is UNVERIFIED (section 7) |
