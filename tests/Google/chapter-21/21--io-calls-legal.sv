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
:name: io_calls_legal
:description: legal forms of the Clause 21 input and output system tasks and functions
:tags: 21.2.1.1 21.2.1.2 21.2.1.4 21.3.1 21.3.2 21.3.3 21.3.4.4 21.4 21.4.1 21.4.3 21.5 21.6 21.7.1.2 21.7.3.1
*/

module sub;
  logic v;
endmodule

module top;
  integer mcd, fd, code;
  string s;
  byte barr [0:15];
  logic [7:0] packed_v;
  logic [7:0] mem [0:15];
  logic [7:0] mem3 [0:1][0:3];
  int dyn [];
  int q [$];
  logic [7:0] aa [int];
  int two_state [0:3];
  real rv;
  wire w;
  sub u();

  initial begin
    // 21.3.1, 21.3.2: multichannel descriptor
    mcd = $fopen("cpu.dat");
    $fdisplay(mcd | 1, "reset at %0t", $time);
    $fclose(mcd);
    fd = $fopen("data.bin", "rb");
    // 21.3.3: formatting data to a string
    $swrite(s, "a=", packed_v);
    $swriteb(packed_v, packed_v);
    $swriteh(barr, packed_v);
    $swriteo(s, packed_v);
    $sformat(s, "x=%0d", packed_v);
    s = $sformatf("%h", packed_v);
    // 21.3.4.4: reading binary data into a memory
    code = $fread(mem, fd);
    code = $fread(mem, fd, 2);
    code = $fread(mem, fd, 2, 4);
    code = $fread(mem, fd, , 4);
    // 21.4, 21.4.3: addresses, a partially indexed array, a slice
    $readmemh("mem.hex", mem, 2);
    $readmemb("mem.bin", mem, 2, 9);
    $readmemh("mem.hex", mem3[1]);
    $readmemh("mem.hex", mem[4:7], 5, 6);
    // 21.4.1: dynamic array, queue, associative array with an integral index
    $readmemh("mem.hex", dyn);
    $readmemh("mem.hex", q);
    $readmemh("mem.hex", aa);
    // 21.5: writing memory data
    $writememh("out.hex", mem);
    $writememb("out.bin", mem, 1);
    $writememh("out.hex", mem, 1, 3);
    $writememb("out.bin", two_state);
    $writememh("out.hex", aa);
    // 21.2.1.1, 21.2.1.2, 21.2.1.4: format specifications
    $display("%m %l %%");
    $display("%h %x %d %o %b %c", packed_v, packed_v, packed_v, packed_v, packed_v, packed_v);
    $display("%e %f %g %t", rv, rv, rv, $time);
    $display("%p %0p %s %u %z", mem, mem, s, packed_v, packed_v);
    $display("%v", w);
    $display("%0d %5h %10b", packed_v, packed_v, packed_v);
    $display(s, barr);
    // 21.6: command line input
    if ($value$plusargs("R=%e", rv)) $display("r");
    if ($value$plusargs("S=%s", s)) $display("s");
    // 21.7.1.2: levels and modules or variables
    $dumpvars(1, top);
    $dumpvars(0, top.u, top.u.v);
    // 21.7.3.1: omitted scope list, path name to a module
    $dumpports(, "ports.vcd");
    $dumpports(top.u, "u.vcd");
  end
endmodule
