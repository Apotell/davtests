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

// Associative array index types, and the index values and methods they allow (IEEE 1800-2023 Sec 7.8-7.12).

typedef struct { real r; } Rt;
typedef struct { int a; } It;
class C; endclass
module top;
  int a1[struct {int a;}];
  int a2[real];
  int a3[shortreal];
  int a4[Rt];
  int a5[int];
  int a6[string];
  int a7[C];
  int a8[*];
  int a9[It];
  int a10[enum {X, Y}];
  class D; endclass
  D d;
  int q[$];
  int i;
  real r;
  initial begin
    a6[5] = 1;
    a7[d] = 1;
    a7[3] = 1;
    i = a8[r];
    foreach (a8[j]) begin end
    q = a8.find_index with (item > 0);
    q = a8.find with (item > 0);
    q = a8.find with (item.index > 0);
    void'(a8.first(i));
    void'(a8.last(i));
    void'(a8.next(i));
    void'(a8.prev(i));
    void'(a6.first(i));
  end
endmodule
