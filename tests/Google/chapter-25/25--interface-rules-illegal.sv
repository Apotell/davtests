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
:name: interface_rules_illegal
:description: interface header, timeunit, modport prototype default and modport expression rules
:should_fail_because: each interface breaks a rule of Clause 25 decidable from the source
:tags: 25.3 25.5.4 25.7
*/

package p;
  typedef logic [3:0] nib_t;
endpackage

// 25.3: the package import is followed by neither a parameter port list nor a port list
interface i_imp import p::*; ;
  nib_t n;
endinterface

// 25.3: a timeunits_declaration after an item does not match the first
interface i_tu;
  timeunit 1ns;
  logic a;
  timeunit 1ps;
endinterface

// 25.7: the call needs the default of b, which the prototype does not give
interface i_d;
  function automatic int f(int a, int b = 2);
    return a + b;
  endfunction
  modport mp(import function int f(int a, int b));
endinterface

module m(i_d.mp s);
  int r;
  initial r = s.f(1);
endmodule

// 25.5.4: an untyped assignment pattern as a modport expression
interface i_e;
  logic [3:0] a, b;
  modport mp(input .P('{a, b}));
endinterface

module top;
  i_imp u1();
  i_tu u2();
  i_d u3();
  m u4(u3.mp);
  i_e u5();
endmodule
