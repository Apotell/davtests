/*
 Copyright 2020 Apotell

 Licensed under the Apache License, Version 2.0 (the "License");
 you may not use this file except in compliance with the License.
 You may obtain a copy of the License at

 http://www.apache.org/licenses/LICENSE-2.0

 Unless required by applicable law or agreed to in writing, software
 distributed under the License is distributed on an "AS IS" BASIS,
 WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 See the License for the specific language governing permissions and
 limitations under the License.

/*
:name: io_call_rules_illegal
:description: Clause 21 input and output system calls that break a rule of the standard
:tags: 21.2.1.1 21.2.1.2 21.2.1.4 21.2.3 21.3.1 21.3.3 21.3.4 21.3.4.3 21.3.8 21.4 21.4.1 21.5.3 21.6 21.7.1.3 21.7.3.1
*/

module top;
  int uarr [0:3];
  typedef struct { int a; int b; } us_t;
  us_t us;
  string str;
  wire [3:0] wvec;
  real rv;
  integer fd, code, x;
  logic [7:0] saa [string];
  initial begin
    $display(uarr);
    $display(us);
    $display("%d", uarr);
    $display("%-3d", x);
    $display("%v", wvec);
    $swrite(5, "x");
    $swrite(rv, "x");
    code = $sscanf(str, "%d", uarr);
    $readmemh("f.hex", saa);
    $writememh("f.hex", saa);
    if ($value$plusargs("X=%c", x)) $display("x");
    $dumpports(top, top, "f.vcd");
    $fclose();
    $fclose(fd, fd);
    code = $feof();
    code = $fgetc(fd, x);
    $readmemh("f.hex");
    $monitoron(1);
    $dumpoff(1);
  end
endmodule
