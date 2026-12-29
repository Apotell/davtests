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
:name: aggregate_forms_legal
:description: legal Clause 7 forms: struct member defaults, packed signed structs, casts and array arguments
:tags: 7.2 7.2.1 7.2.2 7.6 7.7
*/

module top;
  parameter int K = 3;
  typedef struct {
    int addr = 1 + K;
    int crc;
    byte data [4] = '{4{1}};
  } packet1;
  packet1 p1;
  packet1 pi = '{1, 2, '{2, 3, 4, 5}};
  typedef struct {logic [7:0] a = 8'h5; logic b;} ns_t;
  wire ns_t w;
  struct packed signed {bit [3:0] a; bit [3:0] b;} [1:0] sp;
  typedef int ua_t [2];
  ua_t ua;
  bit [63:0] pk;
  int b5[1:3][0:2];
  task fun(int a[3:1][3:1]); endtask
  initial begin
    ua = ua_t'(pk);
    fun(b5);
  end
endmodule
