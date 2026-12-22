## 7. Decisions and open items

| Topic | Decision | Effect on this report |
|---|---|---|
| Coverage sheet | A reference for topic names only; it may be out of date | Scope and statuses come from the IEEE 1800-2023 text of clause 28 and the 2026-12-18 run |
| Elaborated model | It comes from an HLC option whose name is still unknown; HLC's default flow builds the definition model only | The per-instance part-selects of 28.3.6 and ResolvedNetTypeIsWire are UNVERIFIED; every bug was seen in the default flow |
| Simulation and evaluation | Run-time behaviour and the values the gates and nets produce are out of scope | @RUNTIME@ of the @NREQ@ requirements are Not tested for that reason alone (section 6) |
| Rules no test asserts | A repro decides: Not tested when HLC is right, Not supported or Partially supported when it is wrong | 45 repros (r01-r45). @NOCASE@ of the @NREQ@ requirements have no case that checks them, and all 10 bugs are shown by repros |
| Clause numbers | Programs are counted under their IEEE 1800-2023 subclause by `clause_map.json`: the 2 programs named 28.3 go to 28.3.6, whose rule their headers cite | Sections 3 and 5 count them under 28.3.6 (OBS-1); 28.3 counts no program |
| Subclauses missing from the generated outline | 28.4, 28.6, 28.15.1, 28.15.3 and 28.16.1 are in the standard but not in `lrm_outline.txt` | They are covered from the clause text; section 5 lists all 33 subclauses |
| Model-consistency errors and binding warnings | A rule that HLC meets only through an error of another kind, or through the `Failed to bind` warning that a legal line also gets, is not counted as checked | The CP5853 error of BUG-3 and OBS-4 is on legal and illegal range bounds alike, so a rejected non-constant range (r24) is Not tested, not Supported |
| Newer suite | The report stays on bd6dd7023 with HLC 1.84 | origin/master has newer commits that change 6 files of the chapter 28 tests and fixtures; they were not built |
| Fixtures | The repository is not changed; the fix goes in the TEST table | No test defect was found |
| Interpretations | Kept for now, each marked "(interpretation)" and listed below | 3 interpretations |
| Platform | Windows results only, for now | All results come from Windows 11 |

**Inputs needed**

- The name of the HLC option that produces the elaborated model, to run ResolvedNetTypeIsWire and the per-instance part-select rule of 28.3.6 and to confirm that it changes none of BUG-1 to BUG-10.
- Whether tran, tranif0 and tranif1 may connect vector nets (OBS-5): 28.8 limits only the rtran family to scalar nets and bit-selects.
- Confirmation of the three interpretations below, or a different reading.
- Whether the programs named `28.3--...` should be renamed `28.3.6--...` (OBS-1), and whether tests for gates, switches, strengths and delays should be added: no chapter 28 program declares a primitive.

**Interpretations kept for now**

- 28.3.5 gives the range rule "two constant expressions, left-hand index (lhi) and right-hand index (rhi)" for instances of gates and switches. This report reads it as applying to arrays of module instances too, so the two programs' array ranges (ArraysOfInstances, DeclarationsAndArrays) are counted for the 28.3.5 range row (section 1).
- 28.8 says "The bidirectional terminals of rtran, rtranif1, and rtranif0 devices shall be connected only to scalar nets or bit-selects of vector nets. tran, tranif1, and tranif0 devices may also be connected to nets of user-defined net types." This report reads the second sentence as allowing user-defined net types on the tran family only, so `rtran g4 (a1, b1);` on such nets (r31 line 10) is BUG-10.
- 28.8 "A bidirectional switch may not connect nets of two different user-defined net types or a user-defined net type and a built-in net type" is read as a prohibition that a compiler can check from the net declarations, so `tran g2 (a1, a2);` and `tran g3 (a1, w);` (r31 lines 8 and 9) are BUG-9.
