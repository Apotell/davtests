| 21.1 | General | none | Informative | None | Not applicable |
| 21.2 | Display system tasks | none | Informative introduction | None | Not applicable |
| 21.2.1 | The display and write tasks | 21.2--display, 21.2--display-boh, 21.2--write, 21.2--write-boh | 4 programs, 45 cases: 44 PASS, 1 SKIPPED. The eight calls are modelled with their names and arguments. Repro r03: `$display;` and `$write;` are accepted. The missing newline of `$write` is run time (its case is skipped, TEST-1) | None | Supported |
| 21.2.1.1 | Format specifications | none | No program is counted under 21.2.1.1. Repro r01: the undefined specifier `%k` and a missing argument are reported (OBS-3). Repros r02 and r16: an unpacked `int` array as an argument or with `%d` is accepted | BUG-1 | Partially supported |
| 21.2.1.2 | Size of displayed data | none | No program is counted under 21.2.1.2. The width is run time | None | Not tested |
| 21.2.1.3 | Unknown and high-impedance values | none | No program is counted under 21.2.1.3. The display is run time | None | Not tested |
| 21.2.1.4 | Strength format | none | No program is counted under 21.2.1.4. Repro r16: `%v` with a 4-bit vector is accepted, with a scalar it is legal | BUG-2 | Partially supported |
| 21.2.1.5 | Hierarchical name format | none | No program is counted under 21.2.1.5. The display is run time | None | Not tested |
| 21.2.1.6 | Assignment pattern format | none | No program is counted under 21.2.1.6. The display is run time | None | Not tested |
| 21.2.1.7 | String format | none | No program is counted under 21.2.1.7. Repro r16: `%s` with no argument is reported (OBS-3) | None | Not tested |
| 21.2.2 | Strobed monitoring | 21.2--strobe | 1 program, 9 cases: 9 PASS. The four strobe calls are modelled in an always block. When they run is run time | None | Supported |
| 21.2.3 | Continuous monitoring | 21.2--monitor | 1 program, 6 cases: 6 PASS. The six calls are modelled. Repro r03: `$monitoron(1)` and `$monitoroff(a)` are accepted. What the tasks display is run time | BUG-3 | Partially supported |
| 21.3 | File input/output system tasks and system functions | none | Informative introduction | None | Not applicable |
| 21.3.1 | Opening and closing files | 21.3--file | 1 program, 10 cases: 10 PASS. `$fopen` and `$fclose` are modelled. Repro r04: wrong argument counts and the type `"q"` are accepted. The descriptors are run time | BUG-4 | Partially supported |
| 21.3.2 | File output system tasks | 21.3--fdisplay, 21.3--fdisplay-boh, 21.3--fmonitor, 21.3--fstrobe, 21.3--fwrite, 21.3--fwrite-boh | 6 programs, 93 cases: 93 PASS. The 16 file output tasks are modelled with the descriptor first. Repro r05: a call with no descriptor is accepted. The output is run time | BUG-5 | Partially supported |
| 21.3.3 | Formatting data to a string | none | No program is counted under 21.3.3. Repro r06: `$swrite`, `$sformat` and `$sformatf` with legal arguments are accepted, and calls with no format or a constant output are accepted too; the format mismatch of line 13 is reported (OBS-3) | BUG-6 | Partially supported |
| 21.3.4 | Reading data from a file | none | No program is counted under 21.3.4. The rule on the open type is run time | None | Not tested |
| 21.3.4.1 | Reading a character at a time | 21.3--fgetc, 21.3--ungetc | 2 programs, 26 cases: 26 PASS. `$fgetc` and `$ungetc` are modelled. Repro r07: wrong argument counts are accepted. The values are run time | BUG-7 | Partially supported |
| 21.3.4.2 | Reading a line at a time | 21.3--fgets | 1 program, 14 cases: 14 PASS. `$fgets` is modelled. Repro r07: `$fgets(s)` is accepted. The line read is run time | BUG-8 | Partially supported |
| 21.3.4.3 | Reading formatted data | 21.3--fscanf, 21.3--sscanf | 2 programs, 25 cases: 25 PASS. `$fscanf` and `$sscanf` are modelled. Repros r07 and r15: wrong argument counts and `%d` into an unpacked array are accepted. The matching is run time | BUG-9 | Partially supported |
| 21.3.4.4 | Reading binary data | 21.3--fread | 1 program, 12 cases: 12 PASS. `$fread(c, fd)` is modelled. Repros r07 and r20: `$fread(c)` and a fifth argument are accepted; the memory forms are legal. The data read is run time | BUG-10 | Partially supported |
| 21.3.5 | File positioning | 21.3--fpos | 1 program, 15 cases: 15 PASS. `$ftell`, `$fseek` and `$rewind` are modelled. Repro r08: wrong argument counts are accepted. The positions are run time | BUG-11 | Partially supported |
| 21.3.6 | Flushing output | 21.3--fflush | 1 program, 14 cases: 14 PASS. `$fflush()` is modelled. Repro r08: `$fflush(fd, fd)` is accepted. The flush is run time | BUG-12 | Partially supported |
| 21.3.7 | I/O error status | 21.3--ferror | 1 program, 19 cases: 19 PASS. `$ferror(fd, str)` is modelled. Repro r08: `$ferror(fd)` is accepted. The error text is run time | BUG-13 | Partially supported |
| 21.3.8 | Detecting EOF | 21.3--feof | 1 program, 13 cases: 13 PASS. `$feof(fd)` is modelled. Repro r08: `$feof()` is accepted. The result is run time | BUG-14 | Partially supported |
| 21.4 | Loading memory array data from a file | 21.4--readmemb, 21.4--readmemh | 2 programs, 22 cases: 22 PASS. `$readmemb` and `$readmemh` are modelled with a file name variable and a memory. Repros r09 and r18: wrong argument counts, a scalar memory, a range on a higher dimension and an address outside a slice are accepted. The load is run time | BUG-15, BUG-16 | Partially supported |
| 21.4.1 | Reading packed data | none | No program is counted under 21.4.1. Repro r18: dynamic arrays, queues and an integral-index associative array are accepted; a string-indexed associative array is accepted too | BUG-17 | Partially supported |
| 21.4.2 | Reading 2-state types | none | No program is counted under 21.4.2. The range error is run time | None | Not tested |
| 21.4.3 | File format considerations for multidimensional unpacked arrays | none | No program is counted under 21.4.3. Repro r18: a two-dimensional memory is accepted. The file format is run time | None | Not tested |
| 21.5 | Writing memory array data to a file | none | No program is counted under 21.5. Repro r10: `$writememb` and `$writememh` with legal arguments are accepted; wrong argument counts and a scalar memory are accepted too | BUG-18 | Partially supported |
| 21.5.1 | Writing packed data | none | No program is counted under 21.5.1. The data written is run time | None | Not tested |
| 21.5.2 | Writing 2-state types | none | No program is counted under 21.5.2. The data written is run time | None | Not tested |
| 21.5.3 | Writing addresses to output file | none | No program is counted under 21.5.3. The file content is run time | None | Not tested |
| 21.6 | Command line input | 21.6--test, 21.6--value | 2 programs, 22 cases: 22 PASS. `$test$plusargs` and `$value$plusargs` are modelled. Repro r11: wrong argument counts and the format `%q` are accepted. The matching is run time | BUG-19 | Partially supported |
| 21.7 | Value change dump (VCD) files | none | Informative introduction | None | Not applicable |
| 21.7.1 | Creating 4-state VCD file | 21.7--dumpfile | 1 program, 14 cases: 14 PASS. Seven dump tasks are modelled by 21.7--dumpfile, counted here for the subclauses 21.7.1.1 to 21.7.1.6. A pointer to the tasks of those subclauses | None | Not applicable |
| 21.7.1.1 | Specifying name of dump file (`$dumpfile`) | 21.7--dumpfile | No program is counted under 21.7.1.1; 21.7--dumpfile (counted under 21.7.1) models `$dumpfile("out.vcd")`. Repro r12: a second argument is accepted | BUG-20 | Partially supported |
| 21.7.1.2 | Specifying variables to be dumped (`$dumpvars`) | 21.7--dumpfile | No program is counted under 21.7.1.2; 21.7--dumpfile (counted under 21.7.1) models `$dumpvars;`. Repros r12 and r14: the forms with a module or a variable are legal and an undeclared name is reported. Which variables are dumped is run time | None | Supported |
| 21.7.1.3 | Stopping and resuming the dump (`$dumpoff/$dumpon`) | 21.7--dumpfile | No program is counted under 21.7.1.3; 21.7--dumpfile (counted under 21.7.1) models both calls. Repro r12: an argument is accepted | BUG-20 | Partially supported |
| 21.7.1.4 | Generating a checkpoint (`$dumpall`) | 21.7--dumpfile | No program is counted under 21.7.1.4; 21.7--dumpfile (counted under 21.7.1) models the call. Repro r12: an argument is accepted | BUG-20 | Partially supported |
| 21.7.1.5 | Limiting size of dump file (`$dumplimit`) | 21.7--dumpfile | No program is counted under 21.7.1.5; 21.7--dumpfile (counted under 21.7.1) models the call. Repro r12: no argument and two arguments are accepted | BUG-20 | Partially supported |
| 21.7.1.6 | Reading dump file during simulation (`$dumpflush`) | 21.7--dumpfile | No program is counted under 21.7.1.6; 21.7--dumpfile (counted under 21.7.1) models the call. Repro r12: an argument is accepted | BUG-20 | Partially supported |
| 21.7.2 | Format of 4-state VCD file | none | Informative heading | None | Not applicable |
| 21.7.2.1 | Syntax of 4-state VCD file | none | No program is counted under 21.7.2.1. File content; HLC does not simulate | None | Not tested |
| 21.7.2.2 | Formats of variable values | none | No program is counted under 21.7.2.2. File content; HLC does not simulate | None | Not tested |
| 21.7.2.3 | Description of keyword commands | none | No program is counted under 21.7.2.3. File content; HLC does not simulate | None | Not tested |
| 21.7.3 | Creating extended VCD file | 21.7--dumpports | Informative heading | None | Not applicable |
| 21.7.3.1 | Specifying dump file name and ports to be dumped (`$dumpports`) | 21.7--dumpports | No program is counted under 21.7.3.1; 21.7--dumpports (counted under 21.7.3) models `$dumpports(top, fname)`. Repro r13: a string literal and r14: a variable or an undeclared name as scope are reported (OBS-3). Repro r19: a repeated scope or file name is accepted | BUG-21 | Partially supported |
| 21.7.3.2 | Stopping and resuming the dump (`$dumpportsoff/$dumpportson`) | 21.7--dumpports | No program is counted under 21.7.3.2; 21.7--dumpports (counted under 21.7.3) models both calls. Repro r13: two arguments are accepted | BUG-22 | Partially supported |
| 21.7.3.3 | Generating a checkpoint (`$dumpportsall`) | 21.7--dumpports | No program is counted under 21.7.3.3; 21.7--dumpports (counted under 21.7.3) models the call. Repro r13: two arguments are accepted | BUG-22 | Partially supported |
| 21.7.3.4 | Limiting size of dump file (`$dumpportslimit`) | 21.7--dumpports | No program is counted under 21.7.3.4; 21.7--dumpports (counted under 21.7.3) models the call. Repro r13: no argument is accepted | BUG-22 | Partially supported |
| 21.7.3.5 | Reading dump file during simulation (`$dumpportsflush`) | 21.7--dumpports | No program is counted under 21.7.3.5; 21.7--dumpports (counted under 21.7.3) models the call. Which buffers are flushed is run time | None | Supported |
| 21.7.3.6 | Description of keyword commands | none | No program is counted under 21.7.3.6. File content; HLC does not simulate | None | Not tested |
| 21.7.3.6.1 | `$vcdclose` | none | No program is counted under 21.7.3.6.1. File content; HLC does not simulate | None | Not tested |
| 21.7.3.7 | General rules for extended VCD system tasks | none | No program is counted under 21.7.3.7. Repro r13: `$dumpports;` is accepted. The rules are run time | None | Not tested |
| 21.7.4 | Format of extended VCD file | none | Informative heading | None | Not applicable |
| 21.7.4.1 | Syntax of extended VCD file | none | No program is counted under 21.7.4.1. File content; HLC does not simulate | None | Not tested |
| 21.7.4.2 | Extended VCD node information | none | No program is counted under 21.7.4.2. File content; HLC does not simulate | None | Not tested |
| 21.7.4.3 | Value changes | none | No program is counted under 21.7.4.3. File content; HLC does not simulate | None | Not tested |
| 21.7.4.3.1 | State characters | none | No program is counted under 21.7.4.3.1. File content; HLC does not simulate | None | Not tested |
| 21.7.4.3.2 | Drivers | none | No program is counted under 21.7.4.3.2. File content; HLC does not simulate | None | Not tested |
| 21.7.4.4 | Extended VCD file format example | none | Informative example | None | Not applicable |
| 21.7.5 | VCD SystemVerilog type mappings | none | No program is counted under 21.7.5. File content; HLC does not simulate | None | Not tested |
