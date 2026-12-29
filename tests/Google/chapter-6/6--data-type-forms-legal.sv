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
:name: data_type_forms_legal
:description: legal forms of Clause 6 data types, constants, lifetimes, type references and casts
:tags: 6.13 6.16 6.17 6.18 6.19 6.20.1 6.20.6 6.20.7 6.21 6.23 6.24.1
*/

interface intf_i;
  typedef int data_t;
endinterface

class cls;
  int prop;
  task run();
    int mloc;
    prop <= 1;
  endtask
endclass

module psub #(parameter int A = 1) ();
  parameter int B = 2;
endmodule

module isub(intf_i p);
  typedef p.data_t my_data_t;
  my_data_t data;
endmodule

program automatic prg;
  int pst;
  task pt(int parg);
    int ploc;
  endtask
endprogram

module top;
  union tagged { void Invalid; int Valid; } tu;
  string s1, s2, s3;
  bit sb;
  event e1, e2;
  typedef struct fs_t;
  typedef struct {int a;} fs_t;
  typedef int arr_t [3];
  arr_t av;
  fs_t fv;
  enum logic [2:0] {LA, LB} le;
  enum {EA, EB = 7, EC} ee;
  const int cv = 5;
  parameter UNB = $;
  int q[$];
  logic [3:0] a4, b4;
  logic [7:0] c8;
  int st0;
  initial begin
    int st1;
    automatic int auto1;
    s3 = {s1, s2};
    s3 = {3{s1}};
    sb = (s1 == s2);
    sb = (s1 < s2);
    s3[0] = "a";
    s3 = string'(c8);
    e2 = e1;
    e1 = null;
    sb = (e1 == e2);
    sb = (e1 != null);
    sb = (type(a4) == type(b4));
    sb = (type(a4) != type(c8));
    sb = (type(a4) === type(b4));
    sb = (type(a4) !== type(c8));
    c8 = 8'(a4);
    c8 = signed'(a4);
    c8 = unsigned'(a4);
    c8 = const'(a4);
    sb = (c8 inside {[$:5]});
    sb = $isunbounded(UNB);
    for (int li = 0; li < 2; li++) st0 = li;
  end
  task automatic t1();
    int auto2;
    static int st3;
  endtask
  intf_i ii();
  isub u_isub(ii);
  psub u_psub();
endmodule
