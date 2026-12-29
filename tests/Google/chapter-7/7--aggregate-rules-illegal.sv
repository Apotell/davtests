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
:name: aggregate_rules_illegal
:description: declarations, assignments and calls that break a rule of Clause 7
:should_fail_because: each marked line breaks a "shall", "not allowed" or "error" rule of Clause 7
:tags: 7.2 7.2.2 7.6 7.7 7.8.1 7.9.4 7.9.5 7.9.6 7.9.7 7.9.9 7.9.10 7.12.1 7.12.2 7.12.4
*/

module top;
  struct {bit a; bit b;} [3:0] s_pd;              // 7.2: packed dimension without packed
  union {bit [1:0] a; bit [1:0] b;} [1:0] u_pd;   // 7.2: packed dimension without soft or packed
  int v;
  struct {int a = v; int b;} s_nc;                // 7.2.2: default is not a constant expression
  struct {int a = 1; union {int x; bit [31:0] y;} u;} s_un;  // 7.2.2: default in a struct with a union
  int up[2];
  bit [1:0][31:0] pk;
  int A[10:1];
  int C[24:1];
  int wa[*];
  int ix;
  int q[$];
  int aa_s[string];
  int aa_i[int];
  int fx[4];
  logic b1[3:1][3:1];
  event b2[3:1][3:1];
  int b3[3:1];
  int b4[3:1][4:1];
  task fun(int a[3:1][3:1]); endtask
  task tf(int a[4]); endtask
  initial begin
    up = pk;                                      // 7.6: packed to unpacked without a cast
    A = C;                                        // 7.6: different number of elements
    fun(b1);                                      // 7.7: incompatible element type
    fun(b2);                                      // 7.7: incompatible type
    fun(b3);                                      // 7.7: incompatible number of dimensions
    fun(b4);                                      // 7.7: incompatible size
    ix = wa.first(ix);                            // 7.9.4: wildcard index type
    ix = wa.last(ix);                             // 7.9.5
    ix = wa.next(ix);                             // 7.9.6
    ix = wa.prev(ix);                             // 7.9.7
    q = wa.find_index with (item == 1);           // 7.8.1, 7.12.1: index locator on wildcard
    q = wa.find_first_index with (item == 1);     // 7.8.1, 7.12.1
    q = wa.unique_index;                          // 7.8.1, 7.12.1
    q = wa.find with (item == item.index);        // 7.12.4: index query on wildcard
    aa_s = aa_i;                                  // 7.9.9: different index types
    fx = aa_s;                                    // 7.9.9: associative to fixed-size
    aa_s = fx;                                    // 7.9.9: fixed-size to associative
    tf(aa_s);                                     // 7.9.10: associative to a fixed-size formal
    q.shuffle with (item);                        // 7.12.2: with clause on shuffle
  end
endmodule
