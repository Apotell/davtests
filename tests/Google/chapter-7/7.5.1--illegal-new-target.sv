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

// new[] targets and array assignment compatibility (IEEE 1800-2023 Sec 7.5.1, 7.6, 7.7, 7.9.9, 7.9.10).

module top;
  int dyn[];
  int fixed[4];
  int q[$];
  int assoc[string];
  int scalar;
  initial begin
    dyn = new[4];
    dyn = new[8](dyn);
    fixed = new[4];
    q = new[2];
    assoc = new[3];
    scalar = new[1];
  end
  string sa[3];
  int A[10:1];
  int C[8];
  bit [7:0] pk;
  bit up[8];
  int aa[int];
  int f[4];
  task fun(int a[3:1][3:1]); endtask
  task gun(int s[int]); endtask
  logic b2[3:1][3:1];
  event b3[3:1][3:1];
  int b4[3:1];
  int b5[3:1][4:1];
  initial begin
    dyn = new[4](sa);
    A = C;
    up = pk;
    f = aa;
    aa = dyn;
    fun(b2);
    fun(b3);
    fun(b4);
    fun(b5);
    gun(assoc);
  end
endmodule
