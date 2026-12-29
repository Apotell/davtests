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
:name: class_rules_illegal
:description: Clause 8 declarations, assignments and calls that break a "shall", "illegal" or "not allowed" rule
:should_fail_because: each marked line breaks a rule of Clause 8
:tags: 8.4 8.5 8.7 8.10 8.11 8.16 8.18 8.19 8.20 8.21 8.24 8.26 8.26.7 8.26.9 8.30.1
*/

class ha_cls; int x; endclass
class hb_cls; int y; endclass
class vec_cls #(parameter width = 7, type T = int);
endclass

class sc_cls;
  static function new(); endfunction                 // 8.7: static constructor
endclass
class vc_cls;
  virtual function new(); endfunction                // 8.7: virtual constructor
endclass
class vs_cls;
  virtual static function void v(); endfunction      // 8.10: virtual static method
endclass

class base_cls; int b; endclass
class sub_cls extends base_cls; int s; endclass

class mod_cls;
  local protected int a;                             // 8.18: local and protected
  local local int b;                                 // 8.18: duplicate modifier
  rand randc int c;                                  // 8.3: rand and randc
  virtual virtual function void w(); endfunction     // 8.3: virtual twice
endclass

class sk_cls;
  static const int k;                                // 8.19: static instance constant
endclass

class gc_cls;
  const int g = 5;
  const int i;
  function new(); g = 6; i = 1; endfunction          // 8.19: global constant assigned
  function void m(); i = 2; endfunction              // 8.19: instance constant outside new
endclass

class rb_cls;
  virtual function bit r(); endfunction
  virtual function void d(int a = 1); endfunction
  virtual function void n(int a); endfunction
endclass
class rd_cls extends rb_cls;
  virtual function string r(); endfunction           // 8.20: return type does not match
  virtual function void d(int a); endfunction        // 8.20: default removed
  virtual function void n(int a = 1); endfunction    // 8.20: default added
endclass

virtual class ab_cls;
  pure virtual function void p();
endclass
class ac_cls extends ab_cls;                         // 8.21: p not implemented
endclass

class ob_cls;
  extern function void f(int a = 1);
  extern function void g();
endclass
function void ob_cls::f(int a = 2); endfunction      // 8.24: default differs from the prototype
function void ob_cls::g(); endfunction
function void ob_cls::g(); endfunction               // 8.24: second body

typedef int RT;
class rs_cls;
  extern function void f(RT x);
  typedef real RT;
endclass
function void rs_cls::f(RT x); endfunction           // 8.24: RT resolves differently

interface class ii_if;
  pure virtual function void g();
endclass
class in_cls implements ii_if;                       // 8.26: g not implemented
endclass
virtual class iv_cls implements ii_if;               // 8.26.7: g neither implemented nor pure
endclass
interface class ir_if;
endclass

function int outside_this();
  return this.x;                                     // 8.11: this outside a class
endfunction

module top;
  ha_cls a;
  hb_cls b;
  vec_cls #(3) v = new;
  base_cls bh;
  sub_cls sh;
  ir_if r;
  weak_reference #(int) wi;                          // 8.30.1: T is not a class type
  initial begin
    if (a == b) $display("eq");                      // 8.4: handles of unrelated classes
    a++;                                             // 8.4: arithmetic on a handle
    $display((v.T)'(3.45));                          // 8.5: data type through a handle
    sh = bh;                                         // 8.16: superclass to subclass
    r.rand_mode(0);                                  // 8.26.9: rand_mode on an interface class handle
    r.constraint_mode(0);                            // 8.26.9: constraint_mode on an interface class handle
  end
endmodule
