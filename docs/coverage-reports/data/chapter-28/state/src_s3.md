## 3. Build and run

Both programs built with 0 errors (ninja, 5 steps for 2 targets) and each test executable exited with code 0. Of the 13 cases, 13 PASS, 0 FAIL and 0 SKIPPED. Programs are counted under their IEEE 1800-2023 subclause (section 7): the 2 programs named 28.3 are counted under 28.3.6 (OBS-1). No other subclause has a program. A message of HLC that continues on a second line is quoted on one line in this report, with the path of the second line cut to line:column; a long expected-token list of a syntax error (PA5508) is cut after the first words, and each cut is marked "and a token list".

| Clause | Programs | Cases | PASS | FAIL | SKIPPED |
|---|---|---|---|---|---|
| 28.3.6 | 2 | 13 | 13 | 0 | 0 |
| **Total** | **2** | **13** | **13** | **0** | **0** |

BUILD ERROR and CRASH are 0 in every row. No passing case locks in a bug: the five cases that look for the CP6009 width error and the cases on the legal fixture agree with the standard, and no case checks a rule of section 4. Section 2 names the cases per program, with HLC's messages.

### Failed tests

None.

### Skipped tests

None. One case, ResolvedNetTypeIsWire in {I}, runs its checks only when the model is elaborated and passed without running them (section 2).
