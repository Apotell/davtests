| Program · cases | Asserts, in line with the LRM | Asserts against or differently from the LRM | HLC messages in the run log | Known issues |
|---|---|---|---|---|
| 13.3--task · 6/6 | ? | ? | none | ? |
| 13.3.1--task-automatic · 7/7 | ? | ? | none | ? |
| 13.3.1--task-static · 10/10 | ? | ? | `[ERR:CP5887] 19:6: Explicit static or automatic required for a.` | ? |
| 13.4--function · 6/6 | ? | ? | none | ? |
| 13.4.1--function-return · 6/6 | ? | ? | none | ? |
| 13.4.1--function-return-assignment · 5/5 | ? | ? | none | ? |
| 13.4.1--function-void-return · 5/6, 1 skipped | ? | ? | none | ? |
| multiply_defined_subroutine · 10/10 | ? | ? | `[ERR:CP5822] 38:3: Multiply defined task or function "t", 37:3: previous definition.` • `[ERR:CP5822] 60:3: Multiply defined task or function "mf", 59:3: previous definition.` • `[ERR:CP5822] 34:3: Multiply defined task or function "it", 33:3: previous definition.` • `[ERR:CP5822] 56:3: Multiply defined task or function "jt", 55:3: previous definition.` • `[ERR:CP5822] 21:3: Multiply defined task or function "pt", 20:3: previous definition.` • `[ERR:CP5822] 23:3: Multiply defined task or function "pf", 22:3: previous definition.` • `[ERR:CP5822] 46:3: Multiply defined task or function "qt", 45:3: previous definition.` • `[ERR:CP5822] 48:3: Multiply defined task or function "qf", 47:3: previous definition.` • `[ERR:CP5822] 27:3: Multiply defined task or function "ct", 26:3: previous definition.` • `[ERR:CP5822] 52:3: Multiply defined task or function "dm", 51:3: previous definition.` | ? |
| 13.4.2--function-automatic · 7/7 | ? | ? | none | ? |
| 13.4.2--function-recursive · 6/6 | ? | ? | none | ? |
| 13.4.2--function-static · 8/8 | ? | ? | `[ERR:CP5887] 18:6: Explicit static or automatic required for a.` | ? |
| 13.4.3--const-function · 8/8 | ? | ? | none | ? |
| 13.4.4--fork-invalid · 6/6 | ? | ? | `[ERR:CP5907] 20:2: Illegal timing control in function fun.` | ? |
| 13.4.4--fork-valid · 6/6 | ? | ? | none | ? |
| illegal_ref_argument · 2/2 | ? | ? | `[ERR:CP5947] 30:7: Illegal object passed by reference: n.` • `[ERR:CP5947] 31:8: Illegal object passed by reference: n[0].` | ? |
