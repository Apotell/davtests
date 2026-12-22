| Program · cases | Asserts, in line with the LRM | Asserts against or differently from the LRM | HLC messages in the run log | Known issues |
|---|---|---|---|---|
| illegal_instantiation · 2/2 | ? | ? | `[ERR:DL2516] 22:7: Model property "Begin/vpiStmt" has an invalid value of type "RefInstance".` • `[ERR:CP5961] 22:7: Illegal instantiation of i1.` • `[ERR:DL2516] 28:7: Model property "ForkStmt/vpiStmt" has an invalid value of type "RefInstance".` • `[ERR:CP5961] 28:7: Illegal instantiation of inst.` • `[ERR:DL2516] 31:7: Model property "Begin/vpiStmt" has an invalid value of type "RefInstance".` | ? |
| checker_automatic_variable · 1/1 | ? | ? | `[ERR:CP5869] 20:19: Illegal automatic lifetime outside a procedural context: v.` | ? |
| illegal_checker_item · 6/6 | ? | ? | `[ERR:CP5962] 21:5: Illegal item in checker ck.` • `[ERR:CP5962] 24:15: Illegal item in checker ck.` • `[ERR:CP5962] 35:10: Illegal item in checker ck_free.` | ? |
