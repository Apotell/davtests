| Program · cases | Asserts, in line with the LRM | Asserts against or differently from the LRM | HLC messages in the run log | Known issues |
|---|---|---|---|---|
| 12.4--if · 10/10 | ? | ? | none | ? |
| 12.4--if_else · 8/8 | ? | ? | none | ? |
| 12.4.1--if_else_if · 10/10 | ? | ? | none | ? |
| 12.4.2--priority_if · 9/9 | ? | ? | none | ? |
| 12.4.2--unique0_if · 9/9 | ? | ? | none | ? |
| 12.4.2--unique_if · 9/9 | ? | ? | none | ? |
| 12.5--case · 10/10 | ? | ? | none | ? |
| 12.5.1--casex · 11/11 | ? | ? | none | ? |
| 12.5.1--casez · 11/11 | ? | ? | none | ? |
| 12.5.2--case_const · 11/11 | ? | ? | none | ? |
| 12.5.4--case_set · 9/9 | ? | ? | none | ? |
| 12.6.1--case_pattern · 10/12, 2 skipped | ? | ? | `[WRN:DV8514] 31:16: Failed to bind "v".` • `[WRN:DV8514] 32:10: Failed to bind "a".` • `[WRN:DV8514] 32:40: Failed to bind "v".` • `[WRN:DV8514] 33:10: Failed to bind "a".` • `[WRN:DV8514] 33:46: Failed to bind "v1".` • `[WRN:DV8514] 33:50: Failed to bind "v2".` • `[WRN:DV8514] 34:10: Failed to bind "b".` • `[WRN:DV8514] 34:46: Failed to bind "v1".` • `[WRN:DV8514] 34:50: Failed to bind "v2".` • `[WRN:DV8514] 35:10: Failed to bind "c".` • `[WRN:DV8514] 35:40: Failed to bind "v".` • `[ERR:CP5828] 31:16: Undefined variable "v".` | ? |
| 12.6.1--casex_pattern · 10/12, 2 skipped | ? | ? | `[WRN:DV8514] 31:17: Failed to bind "v".` • `[WRN:DV8514] 32:10: Failed to bind "a".` • `[WRN:DV8514] 32:46: Failed to bind "v".` • `[WRN:DV8514] 33:10: Failed to bind "a".` • `[WRN:DV8514] 33:46: Failed to bind "v1".` • `[WRN:DV8514] 33:50: Failed to bind "v2".` • `[WRN:DV8514] 34:10: Failed to bind "b".` • `[WRN:DV8514] 34:46: Failed to bind "v1".` • `[WRN:DV8514] 34:50: Failed to bind "v2".` • `[WRN:DV8514] 35:10: Failed to bind "c".` • `[WRN:DV8514] 35:46: Failed to bind "v".` • `[ERR:CP5828] 31:17: Undefined variable "v".` | ? |
| 12.6.1--casez_pattern · 10/12, 2 skipped | ? | ? | `[WRN:DV8514] 31:17: Failed to bind "v".` • `[WRN:DV8514] 32:10: Failed to bind "a".` • `[WRN:DV8514] 32:46: Failed to bind "v".` • `[WRN:DV8514] 33:10: Failed to bind "a".` • `[WRN:DV8514] 33:46: Failed to bind "v1".` • `[WRN:DV8514] 33:50: Failed to bind "v2".` • `[WRN:DV8514] 34:10: Failed to bind "b".` • `[WRN:DV8514] 34:46: Failed to bind "v1".` • `[WRN:DV8514] 34:50: Failed to bind "v2".` • `[WRN:DV8514] 35:10: Failed to bind "c".` • `[WRN:DV8514] 35:46: Failed to bind "v".` • `[ERR:CP5828] 31:17: Undefined variable "v".` | ? |
| 12.6.2--if_pattern · 7/8, 1 skipped | ? | ? | `[WRN:DV8514] 32:20: Failed to bind "v".` | ? |
| 12.6.3--conditional_pattern · 9/9 | ? | ? | none | ? |
| 12.7.1--for · 9/9 | ? | ? | none | ? |
| 12.7.2--repeat · 7/7 | ? | ? | none | ? |
| 12.7.3--foreach · 9/9 | ? | ? | none | ? |
| illegal_loop_variable · 4/4 | ? | ? | `[ERR:CP5943] 21:33: Illegal loop variable: j.` • `[ERR:CP5943] 22:30: Illegal loop variable: A.` • `[ERR:CP5943] 29:22: Illegal loop variable: k.` • `[ERR:CP5943] 30:16: Illegal loop variable: b.` | ? |
| 12.7.4--while · 8/8 | ? | ? | `[ERR:CP5887] 18:7: Explicit static or automatic required for i.` | ? |
| 12.7.5--dowhile · 8/8 | ? | ? | `[ERR:CP5887] 18:7: Explicit static or automatic required for i.` | ? |
| 12.7.6--forever · 7/7 | ? | ? | none | ? |
| 12.8--break · 10/10 | ? | ? | none | ? |
| 12.8--continue · 8/8 | ? | ? | none | ? |
| 12.8--return · 10/10 | ? | ? | none | ? |
| 12.8--return_val · 8/8 | ? | ? | none | ? |
