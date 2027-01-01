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
*/

// Nets and selects into nets passed by reference (IEEE 1800-2023 Sec 13.5.2).

module top;
  wire [7:0] n;
  logic [7:0] v;
  int arr[4];
  task automatic t(ref logic [7:0] a);
  endtask
  task automatic tb(ref logic b);
  endtask
  task automatic ti(ref int i);
  endtask
  initial begin
    t(n);
    tb(n[0]);
    t(v);
    tb(v[1]);
    ti(arr[2]);
  end
endmodule

// Other arguments that cannot be passed by reference (IEEE 1800-2023 Sec 13.5.2).
module ref_rules;
  logic [7:0] v;
  logic signed [7:0] sv;
  bit [7:0] bv;
  byte b;
  int i;
  struct packed { logic [7:0] m; } ps;
  task automatic t(ref logic [7:0] a); endtask
  initial begin
    t(i);
    t(b);
    t(sv);
    t(bv);
    t(v[7:0]);
    t(ps.m);
    t({v});
  end
endmodule

// A static subroutine has no reference arguments.
module ref_static_rules;
  task t1(ref logic a); endtask
  task static t2(const ref logic a); endtask
  function int f1(ref logic a); return 0; endfunction
endmodule

// A const ref argument is read-only.
module const_ref_rules;
  task automatic sink(output int o); endtask
  task automatic t(const ref int a, const ref int b []);
    a = 1;
    a++;
    b[0] = 2;
    sink(a);
  endtask
endmodule
