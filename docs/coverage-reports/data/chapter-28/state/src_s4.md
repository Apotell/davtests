## 4. Failure analysis

The chapter 28 evidence shows 10 HLC bugs, all of them against clause 28 rules and all shown by repros: no chapter 28 test fails, none is skipped and none locks in a bug, because no test declares a gate or a switch. None is UNVERIFIED. There are 0 test defects and 5 observations. Bugs are numbered by the clause of the rule each one breaks. TEST-n and OBS-n follow the program order of section 2, then the repros in clause order.

### Bugs in HLC (ready to file as issues)

Each repro is a minimal `.sv` file under `repro/<id>/` in the evidence folder, with its `.hlc` file (`-wd . -timescale=1ns/1ns -d db <id>.sv`) and `out/hlc.log`, run as `hlc.exe -wd <dir> -o <dir>/out -f <id>.hlc -nostdout`; line numbers below refer to the `.sv` file. Where a line is marked as the control, HLC handles it correctly, which shows the construct is accepted and only the stated case is missed. PA5508 syntax messages count columns from 0, all other messages from 1. Every bug was seen in HLC's default flow; whether the still-unnamed elaborating option changes any of them is UNVERIFIED. Of the 45 repros, 9 show the bugs below (r05, r22, r23, r26, r29, r30, r31, r39 and r40); the other 36 show rules that HLC meets, controls and the model facts of section 1.

| ID | Issue title | Clause | Repro | Expected (standard) | Actual (HLC log and model dump) | Component | Covered by a test? |
|---|---|---|---|---|---|---|---|
| BUG-1 | The strength pair (highz1, highz0) is accepted on gates, nets and continuous assignments | 28.3.2 and 28.11 | r05: `or (highz1, highz0) g2 (o, a, b);` (line 3). r39: `assign (highz1, highz0) w = 1'b1;` (line 3). r40: `wire (highz1, highz0) w2 = 1'b1;` (line 2). Control: r04 `and (highz0, highz1) g1 (o, a, b);` and r41 `wire (highz0, highz1) w2 = 1'b1;`, the reverse pair | 28.3.2: "The strength specifications (highz0, highz1) and (highz1, highz0) shall be considered invalid." 28.11: "The combinations (highz0, highz1) and (highz1, highz0) shall be considered illegal." | No message for r05, r39 or r40 (0 errors, 0 warnings). Control: `[SNT:PA5508] 3:15: Syntax error: mismatched input 'highz1' expecting {'supply1', 'strong1', 'pull1', 'weak1'},` (r04) | Parser | No. New should-fail test needed |
| BUG-2 | Two instance arrays with one name in one declaration are accepted | 28.3.5 | r23: `nand #2 t_nand[0:3] (o, a, b), t_nand[4:7] (o2, a2, b2);` (line 5). Control: `nand #2 x_nand[0:3] (o, a, b), y_nand[4:7] (o2, a2, b2);` (line 4) | 28.3.5: "One instance identifier shall be associated with only one range to declare an array of instances." and "The following declaration is illegal:" followed by `nand #2 t_nand[0:3] ( ... ), t_nand[4:7] ( ... );` | No message for line 5 (0 errors, 0 warnings) | Semantic checks | No. New should-fail test needed |
| BUG-3 | A parameter or constant expression as a bound of a gate array is reported as an illegal terminal connection | 28.3.5 | r22: `and g2 [N:0] (o, a, b);` (line 7, `parameter N = 3;`), `and g3 [M:0] (p, q, r);` (line 8, `localparam M = 1;`) and `and g4 [1+2:0] (o, a, b);` (line 9). Control: `and g1 [3:0] (o, a, b);` (line 6). r44: module arrays with parameter bounds (`DFF dff[bits-1:0]`, `dffn #(M) p[1:N]`) give no error | 28.3.5: "The range shall be specified by two constant expressions, left-hand index (lhi) and right-hand index (rhi), separated by a colon and enclosed within a pair of square brackets." | `[ERR:CP5853] 7:17: Illegal primitive terminal connection: o, 4:14: net declaration.`, `[ERR:CP5853] 8:17: Illegal primitive terminal connection: p, 5:14: net declaration.` and `[ERR:CP5853] 9:19: Illegal primitive terminal connection: o, 4:14: net declaration.`; nothing for line 6 | Semantic checks | No. New test needed |
| BUG-4 | The width of a gate array terminal is checked only on the first terminal | 28.3.6 | r26: `and g2 [3:0] (a4, w3, b4);` (line 12, 3-bit second terminal) and `and g3 [3:0] (a4, a4, w3);` (line 13, 3-bit third terminal). Control: `and g1 [3:0] (o8, a4, b4);` (line 11) and `and g4 [1:0] (a4, a4, b4);` (line 14) are rejected; `and g5 [3:0] (a4, a4, b4);` (line 15) is legal | 28.3.6: "The bit length of each port expression in the declared instance-array shall be compared with the bit length of each single-instance port or terminal" and "Too many or too few bits to connect to all the instances shall be considered an error." | No message for lines 12 and 13. Control: `[ERR:CP5853] 11:17: Illegal primitive terminal connection: o8, 7:14: net declaration.` and `[ERR:CP5853] 14:17: Illegal primitive terminal connection: a4, 8:14: net declaration.` | Semantic checks | No. New should-fail test needed |
| BUG-5 | The port widths of an array of module instances are not checked against the instance count | 28.3.6 | r26: `leaf l2 [3:0] (w7);` (line 17, 7 bits for four 2-bit ports), `leaf l3 [3:0] (w9);` (line 18, 9 bits) and `leaf2 l4 [3:0] (w8, w3);` (line 19, 3 bits for four 1-bit ports). Control: `leaf l1 [3:0] (w8);` (line 16, 8 bits) is legal | 28.3.6: "Too many or too few bits to connect to all the instances shall be considered an error." | No message for lines 17-19 (the only messages of r26 are those of lines 11 and 14). Only an interconnect expression is checked (the two chapter 28 programs) | Semantic checks | No. New should-fail test needed |
| BUG-6 | Outputs of a not or buf gate after the first are marked as inputs in the model | 28.5 | r29: `not g1 (o1, o2, a);` (line 3) and `buf g2 (o1, o2, o3, a);` (line 4). Control: `not g5 (o1, a);` (line 7) | 28.5: "The last terminal in the terminal list shall connect to the input of the logic gate, and the other terminals shall connect to the outputs of the logic gate." | No message. Dump: g1 terminal o2 has `vpiDirection: input (1)` (lines 145-147) and g2 terminals o2 and o3 have `vpiDirection: input (1)` (lines 180-191); the first terminal is `output (2)` | Definition model | No. New test needed |
| BUG-7 | The second bidirectional terminal of a pass switch is marked as an input in the model | 28.8 | r29: `tran g3 (a, b);` (line 5) and `rtranif1 g4 (a, b, c);` (line 6) | 28.8: "The first two shall be bidirectional terminals that conduct signals to and from the devices" (tranif0, tranif1, rtranif0 and rtranif1) and "The tran and rtran devices shall have terminal lists containing two bidirectional terminals." | No message. Dump: g3 terminal a has `vpiDirection: inout (3)` and b has `input (1)` (lines 214 and 222); g4: a `inout (3)`, b `input (1)`, c `input (1)` (lines 238, 246 and 255) | Definition model | No. New test needed |
| BUG-8 | A real control input of a pass switch with enable is accepted | 28.8 | r30: `tranif1 g10 (s, t, r);` with `real r;` (line 16). Control: lines 9-11 with a wire, a `logic` and a `bit` control | 28.8: "The control input shall be one of three types: A 4-state net, a 4-state variable, or a 2-state variable." | No message for line 16 (the only messages of r30 are the four CP5853 errors of lines 12-15) | Semantic checks | No. New should-fail test needed |
| BUG-9 | A pass switch between nets of two different user-defined net types, or of a user-defined and a built-in net type, is accepted | 28.8 | r31: `tran g2 (a1, a2);` (line 8, types nt1 and nt2) and `tran g3 (a1, w);` (line 9, nt1 and wire). Control: `tran g1 (a1, b1);` (line 7, both nt1) | 28.8: "A bidirectional switch may not connect nets of two different user-defined net types or a user-defined net type and a built-in net type." | No message for lines 8 and 9 (0 errors, 0 warnings) | Semantic checks | No. New should-fail test needed |
| BUG-10 | rtran on nets of a user-defined net type is accepted (interpretation) | 28.8 | r31: `rtran g4 (a1, b1);` (line 10). Control: the same nets on `tran g1` (line 7) | 28.8: "The bidirectional terminals of rtran, rtranif1, and rtranif0 devices shall be connected only to scalar nets or bit-selects of vector nets. tran, tranif1, and tranif0 devices may also be connected to nets of user-defined net types." Interpretation: the second sentence allows user-defined net types on the tran family only | No message for line 10 (0 errors, 0 warnings) | Semantic checks | No. New should-fail test needed |

### Evidence for each bug

BUG-1 to BUG-5 and BUG-8 to BUG-10 are shown in full in the table above: each repro's log has no message, or the false message, for the stated line. BUG-6 and BUG-7 need the model dump.

#### BUG-6 and BUG-7: terminal directions in the definition model

- Test: none; repro r29 (`repro/r29_terminal_directions/out/hlc.log`).
- Evidence: the model keeps every terminal in order with a `vpiTermIndex`, but only the first terminal of a gate gets its own direction; the others are `input (1)`.
- LRM: 28.5 (outputs of buf and not), 28.8 (bidirectional terminals of tran, rtran, tranif0, tranif1, rtranif0, rtranif1).
- Component: definition model.
- Coverage: no test declares a gate or a switch.

```
126: Gate name:g1 start:3:7 end:3:9:
137: vpiDirection: output (2)
138: vpiExpr RefObj name:o1 start:3:11 end:3:13:
145: vpiDirection: input (1)
146: vpiTermIndex: 1
147: vpiExpr RefObj name:o2 start:3:15 end:3:17:
154: vpiDirection: input (1)
155: vpiTermIndex: 2
156: vpiExpr RefObj name:a start:3:19 end:3:20:
205: SwitchTran name:g3 start:5:8 end:5:10:
214: vpiDirection: inout (3)
215: vpiExpr RefObj name:a start:5:12 end:5:13:
222: vpiDirection: input (1)
223: vpiTermIndex: 1
224: vpiExpr RefObj name:b start:5:15 end:5:16:
```

The block is an excerpt of `repro/r29_terminal_directions/out/hlc.log`, with each line's leading spaces cut and the other lines left out. Line 126 is `not g1 (o1, o2, a);` and line 205 is `tran g3 (a, b);`.

### Test defects

None. The 13 cases agree with the standard, and the case that skips its checks without an elaborated model is gated as the project rule asks.

### Observations

| ID | Program | Observation |
|---|---|---|
| OBS-1 | {E}, {I} | Both programs are named `28.3--...` and tagged `:tags: 28.3`, while their headers cite 28.3.6 and their cases test the instance-array rule of 28.3.6. This report counts them under 28.3.6 (`clause_map.json`, section 7) |
| OBS-2 | {E}, {I} | HLC prints `[NTE:CP5810] Implicit port type (wire)` for ports that declare `wire` themselves: `inout wire p` (ic\_err fixture line 30), `inout wire [1:0] p` (line 33), `inout wire [2:0] p` (line 36) and `output wire out[0:1]` (ic\_instance\_array line 33). It is not printed for `input wire inA[0:1]` or `inout interconnect [7:0] q`. The message says the type is implicit; the notes are harmless but misleading |
| OBS-3 | Repros r07, r25, r33 | After a syntax error HLC prints follow-on messages: `[WRN:DV8514] 3:27: Failed to bind "g1".` after the strength error of r07, three `[ERR:CP5941]` "Duplicate" messages for `o`, `a` and `b` after the unnamed array of r25, and `[ERR:DL2510] 2:11: Unknown or undefined type "huge".` after `trireg (huge) t;` in r33 |
| OBS-4 | Repro r24 | A non-constant bound of a gate array, `and g1 [n:0] (o, a, b);` with `int n = 3;` (line 4), is rejected as it must be, but the message names a terminal, not the range: `[ERR:CP5853] 4:17: Illegal primitive terminal connection: o, 3:14: net declaration.` The same message appears for the legal constant bounds of BUG-3 |
| OBS-5 | Repro r30 | `tran g6 (v, w);` on two 4-bit nets (line 12) is rejected with `[ERR:CP5853] 12:12: Illegal primitive terminal connection: v, 2:14: net declaration.` The text of 28.8 limits only rtran, rtranif1 and rtranif0 to scalar nets and bit-selects; whether tran may connect vectors is not stated, so no verdict is given |
