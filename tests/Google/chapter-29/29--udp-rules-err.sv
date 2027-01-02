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

/*
:name: udp_rules_err
:description: UDP definitions that break a rule of Clause 29 the grammar does not catch
:should_fail_because: each UDP below breaks a "shall" or "illegal" rule of 29.2-29.3.6 or 29.6
:tags: 29.2 29.3.1 29.3.2 29.3.3 29.3.4 29.3.5 29.3.6 29.6 29.7
*/

primitive two_out (o1, o2, a);
  output o1;
  output o2;
  input a;
  table
    0 : 0 ;
  endtable
endprimitive

primitive no_out_decl (o, a);
  input a;
  table
    0 : 0 ;
  endtable
endprimitive

primitive seq_noreg (q, clk, d);
  output q;
  input clk, d;
  table
    (01) 0 : ? : 0 ;
    (01) 1 : ? : 1 ;
  endtable
endprimitive

primitive comb_reg (o, a, b);
  output o;
  reg o;
  input a, b;
  table
    0 0 : 0 ;
  endtable
endprimitive

primitive comb_ansi_reg (output reg o, input a, b);
  table
    0 0 : 0 ;
  endtable
endprimitive

primitive init_wide (output reg q, input s, r);
  initial q = 2'b01;
  table
    1 0 : ? : 1 ;
  endtable
endprimitive

primitive init_z (output reg q, input s, r);
  initial q = 1'bz;
  table
    1 0 : ? : 1 ;
  endtable
endprimitive

primitive init_num (output reg q, input s, r);
  initial q = 5;
  table
    1 0 : ? : 1 ;
  endtable
endprimitive

primitive z_rows (q, a, b);
  output q; reg q;
  input a, b;
  table
    z 1 : ? : 1 ;
    0 0 : ? : z ;
    1 0 : z : 0 ;
  endtable
endprimitive

primitive out_syms (o, a);
  output o;
  input a;
  table
    0 : b ;
    1 : r ;
  endtable
endprimitive

primitive two_edges (q, a, b);
  output q; reg q;
  input a, b;
  table
    r f : 0 : 1 ;
    (01) r : 0 : 1 ;
  endtable
endprimitive

primitive conf_q (o, a, b);
  output o;
  input a, b;
  table
    0 ? : 0 ;
    0 1 : 1 ;
  endtable
endprimitive
