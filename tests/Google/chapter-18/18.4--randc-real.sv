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

// Illegal construct: a real class property declared randc (IEEE 1800-2023 Sec 18.4).

class C;
  randc real r;
endclass

module top;
endmodule

// Types of the random variables below.
class obj;
  int v;
endclass
typedef struct { int a; } us_t;
typedef union { int a; bit [31:0] b; } uu_t;
typedef union tagged packed { bit [7:0] a; bit [7:0] b; } tu_t;
typedef struct packed { bit [3:0] a; bit [3:0] b; } ps_t;
typedef union packed { bit [7:0] a; bit [7:0] b; } pu_t;

// Illegal: types that cannot be randc, or neither rand nor randc (Sec 18.4).
class C_types;
  randc obj c_handle;
  randc us_t c_struct;
  rand uu_t r_union;
  randc uu_t c_union;
  rand tu_t r_tagged;
  randc tu_t c_tagged;
endclass

// Illegal: a random member of a packed structure or of a packed untagged union (Sec 18.4).
typedef struct packed { rand bit [3:0] s_rand; bit [3:0] b; } ps_rand_t;
typedef struct packed { randc bit [3:0] s_randc; bit [3:0] b; } ps_randc_t;
typedef union packed { rand bit [7:0] u_rand; bit [7:0] b; } pu_rand_t;
typedef union packed { randc bit [7:0] u_randc; bit [7:0] b; } pu_randc_t;

// Illegal: qualifiers that exclude each other or are repeated (A.1.9, footnote 10).
class C_qualifiers;
  rand randc bit [3:0] q_rand_randc;
  randc rand bit [3:0] q_randc_rand;
  local protected int q_local_protected;
  static static int q_static_static;
  virtual virtual function void q_virtual_virtual(); endfunction
endclass

// Legal random variables (Sec 18.4).
class L;
  rand bit [7:0] len;
  rand integer data[];
  constraint db { data.size == len; }
  randc bit [3:0] c_dynamic[];
  rand int r_assoc[string];
  randc bit [3:0] c_assoc[string];
  rand int r_queue[$];
  randc bit [3:0] c_queue[$];
  rand obj r_handle;
  rand ps_t r_struct;
  randc ps_t c_struct;
  rand pu_t r_union;
  randc pu_t c_union;
  rand real r_real;
  int not_random;
endclass

// Legal: random members of an unpacked structure (Sec 18.4).
class packet;
  typedef struct {
    randc int addr;
    int crc;
    rand byte data[];
  } header;
  rand header h1;
endclass
