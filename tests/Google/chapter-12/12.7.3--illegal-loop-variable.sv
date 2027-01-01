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

// Illegal foreach loop variables (IEEE 1800-2023 Sec 12.7.3, 18.5.7.1).

class C;
  real A[4];
  constraint c1 { foreach (A[i, j]) A[i] > 0; }
  constraint c2 { foreach (A[A]) A[0] > 0; }
  constraint c3 { foreach (A[k]) A[k] > 0; }
endclass
module top;
  real a [2][3];
  real b [4];
  initial begin
    foreach (a[i, j, k]) begin end
    foreach (b[b]) begin end
    foreach (a[x, y]) begin end
    foreach (a[, y2]) begin end
  end
endmodule

// Other loop variables and arrays that are not legal (IEEE 1800-2023 Sec 12.7.1, 12.7.3).
module loop_rules;
  int arr [4];
  int map [string];
  int w;
  event ev;
  real r;
  task set(output int o); endtask
  task update(inout int o); endtask
  initial begin
    foreach (arr[j]) j = 2;
    foreach (arr[j]) j++;
    foreach (arr[j]) j += 1;
    foreach (arr[j]) set(j);
    foreach (arr[j]) update(j);
    foreach (arr[j]) {j, w} = 1;
    foreach (arr[j]) for (j = 0; j < 2; w++) ;
    foreach (map[s]) s = "a";
    foreach (ev[z]) w = 1;
    foreach (r[z]) w = 1;
    for (int i = k, k = 0; i < 4; i++) ;
  end
endmodule

// Jump statements outside a loop or a subroutine (IEEE 1800-2023 Sec 12.8).
module jump_rules;
  int i;
  function void leave(); break; endfunction
  task skip(); continue; endtask
  initial break;
  initial if (i > 0) continue;
  initial return;
  always_comb begin i = 1; return; end
  final return;
  initial for (int k = 0; k < 2; k++) fork break; join
  initial while (i > 0) fork continue; join_any
  initial repeat (2) fork break; join_none
endmodule

// Return expressions of the wrong type (IEEE 1800-2023 Sec 12.8).
module return_rules;
  typedef struct { int a; } s_t;
  class C; endclass
  class D; endclass
  s_t s;
  int a [2];
  C c;
  D d;
  function int from_struct(); return s; endfunction
  function int from_array(); return a; endfunction
  function int from_class(); return c; endfunction
  function C from_int(); return 5; endfunction
  function C from_other_class(); return d; endfunction
  function void from_void(); return 5; endfunction
endmodule
