## 7. Decisions and open items

| Topic | Decision | Effect on this report |
|---|---|---|
| Coverage sheet | A reference for topic names only; it may be out of date | Scope and statuses come from the IEEE 1800-2023 text of clause 24 and the 2026-12-18 run |
| Elaborated model | It comes from an HLC option whose name is still unknown; HLC's default flow builds the definition model only | The implicit instantiation of nested and top-level programs (24.3) is UNVERIFIED; every bug was seen in the default flow |
| Simulation and evaluation | Run-time behaviour and values are out of scope | 9 requirements are Not tested for that reason alone (section 6) |
| Rules no test asserts | A repro decides: Not tested when HLC is right, Not supported or Partially supported when it is wrong | 34 repros (r01 to r34). 38 of the 41 requirements have no case that checks them, and all 9 bugs are shown by repros |
| Model-consistency errors | A rule that HLC meets only through a model-consistency error (DV8513) that legal code also gets is not counted as checked | BUG-1: the DV8513 error of r11 and r12 is not tied to the illegal item. BUG-2 and BUG-3: the same error on legal code |
| Fixtures | The repository is not changed; the fix goes in the TEST table | No TEST finding in this chapter |
| Newer suite commits | The suite stays on bd6dd7023 | origin/master changes 14 files of the chapter 24 tests and fixtures; they were not built or run |
| Interpretations | Kept for now, each marked "(interpretation)" and listed below | 2 interpretations |
| Platform | Windows results only, for now | All results come from Windows 11 |

**Inputs needed**

- The name of the HLC option that produces the elaborated model, to settle the implicit instantiation row of 24.3 and to confirm that it changes none of BUG-1 to BUG-9.
- Confirmation of the two interpretations below, or a different reading.
- Whether the CP5815 warning on every named program (OBS-1) is intended HLC policy; the LRM has none.

**Interpretations kept for now**

- The 24.6 NOTE says that declaring "another identifier with the same name outside the anonymous program block will generate an error". This report reads it as a requirement although a NOTE is informative, so `int f;` next to an anonymous program's `function int f();` (r22 line 7, r23 line 6) is part of BUG-7.
- Syntax 24-2 lists the items of an anonymous program. This report reads the list as complete, so a variable or an `initial` procedure in an anonymous program is illegal (r24, r25); HLC reports both as syntax errors, so the reading does not change a status.
