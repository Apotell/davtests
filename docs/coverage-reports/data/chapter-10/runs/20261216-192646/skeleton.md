| Program · cases | Asserts, in line with the LRM | Asserts against or differently from the LRM | HLC messages in the run log | Known issues |
|---|---|---|---|---|
| 10.3--proc-assignment--bad · 10/10 | ? | ? | `[ERR:DL2507] 23:2: Illegal lhs of type wire "w".` • `[ERR:DL2516] 23:2: Model property "Assignment/vpiLhs" has an invalid value of type "RefObj".` | ? |
| 10.3.1--net-decl-assignment · 9/9 | ? | ? | none | ? |
| 10.3.1--one-net · 9/9 | ? | ? | `[NTE:CP5810] 16:28: Implicit port type (wire) for "b".` | ? |
| 10.3.2--cont-assignment · 9/9 | ? | ? | none | ? |
| 10.3.3--cont-assignment-delay · 8/8 | ? | ? | none | ? |
| 10.3.3--cont-assignment-net-delay · 9/9 | ? | ? | none | ? |
| strength_lost_on_variable · 2/2 | ? | ? | `[WRN:DL2518] 25:27: Strength lost driving variable: v.` • `[WRN:DL2518] 26:25: Strength lost driving variable: vb.` | ? |
| 10.4.1--blocking-assignment · 10/11, 1 skipped | ? | ? | none | ? |
| 10.4.2--non-blocking-assignment · 8/8 | ? | ? | none | ? |
| 10.6.1--assign-deassign · 12/13, 1 skipped | ? | ? | none | ? |
| 10.6.2--force-release · 12/13, 1 skipped | ? | ? | none | ? |
| assignment_truncation · 4/4 | ? | ? | `[WRN:CP5928] 22:19: Right-hand side truncated in assignment to z.` • `[WRN:CP5928] 25:9: Right-hand side truncated in assignment to x.` • `[WRN:CP5928] 29:9: Right-hand side truncated in assignment to y.` • `[WRN:CP5928] 23:14: Right-hand side truncated in assignment to w.` | ? |
| duplicate_pattern_index · 1/1 | ? | ? | `[ERR:CP5930] 20:29: Duplicate key in assignment pattern: 0, 20:19: previous key.` | ? |
| illegal_alias · 4/4 | ? | ? | `[NTE:CP5810] 20:29: Implicit port type (wire) for "a".` • `[NTE:CP5810] 20:48: Implicit port type (wire) for "b".` • `[NTE:CP5810] 20:68: Implicit port type (wire) for "c".` • `[NTE:CP5810] 20:88: Implicit port type (wire) for "d".` • `[ERR:CP5931] 23:13: Illegal alias statement: b.` • `[ERR:CP5931] 24:13: Illegal alias statement: v.` • `[ERR:DL2516] 24:13: Model property "Alias/vpiRhs" has an invalid value of type "RefObj".` • `[ERR:CP5931] 25:16: Illegal alias statement: u.w.` • `[ERR:CP5931] 26:13: Illegal alias statement: c.` | ? |
