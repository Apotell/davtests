| Program · cases | Asserts, in line with the LRM | Asserts against or differently from the LRM | HLC messages in the run log | Known issues |
|---|---|---|---|---|
| file_in_two_libraries · 1/1 | ? | ? | `[ERR:LB7501] File "$Source01/lib_top.sv" maps to multiple libraries: "lib1, lib2".` | ? |
| illegal_config · 2/2 | ? | ? | `[ERR:LB7502] 22:3: Illegal library cell name: lib2.m.` • `[ERR:LB7505] 24:3: Illegal configuration: other.u1.` | ? |
