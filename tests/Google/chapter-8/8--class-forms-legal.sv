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
:name: class_forms_legal
:description: legal Clause 8 forms: class body parameters, local and protected constructors, virtual overrides, out-of-block methods, interface classes and forward typedefs
:tags: 8.3 8.7 8.20 8.24 8.25.1 8.26.2 8.26.8 8.26.9 8.27
*/

// 8.3: a parameter declared in a class body is a local parameter
class p_cls;
  parameter int P = 1;
endclass

class pp_cls #(int A = 1);
  parameter int B = 2;
endclass

// 8.7: a constructor may be declared local or protected
class lc_cls;
  local function new(); endfunction
endclass

class pc_cls;
  protected function new(); endfunction
endclass

// 8.20: the defaults of an override need not match, only their presence
class vb_cls;
  virtual function void f(int a = 1); endfunction
endclass

class vd_cls extends vb_cls;
  virtual function void f(int a = 2); endfunction
endclass

// 8.20: an override of a virtual method stays virtual without the keyword
class vn_cls extends vb_cls;
  function void f(int a = 3); endfunction
endclass

// 8.24: a return type declared in the class is named with the class scope
typedef real T;
class ob_cls;
  typedef int T;
  extern function T f();
  extern function real f2();
endclass

function ob_cls::T ob_cls::f(); return 1; endfunction
function real ob_cls::f2(); return 1.0; endfunction

// 8.25.1: out-of-block method of a parameterized class
class pob_cls #(int W = 8);
  extern function int width();
endclass

function int pob_cls::width(); return W; endfunction

// 8.26.2: an inherited virtual method implements the interface class method
interface class ic_if;
  pure virtual function void put(int a);
endclass

class ic_base;
  virtual function void put(int a); endfunction
endclass

class ic_impl extends ic_base implements ic_if;
endclass

// 8.26.8: constant default argument values in an interface class method
interface class id_if;
  parameter int D = 4;
  pure virtual function void g(int a = D + 1);
endclass

class id_impl implements id_if;
  virtual function void g(int a = id_if::D + 1); endfunction
endclass

// 8.26.9: randomize() through an interface class handle
interface class ir_if;
endclass

// 8.27: forward typedef without the class keyword
typedef fw_cls;
class fu_cls;
  fw_cls h;
endclass

class fw_cls;
  fu_cls h;
endclass

// 8.27: forward typedef of a parameterized class
typedef class fp_cls;
module top;
  fp_cls #(1, real) v2;
  fp_cls #(.p(2), .T(real)) v3;
  ir_if r;
  initial begin
    void'(r.randomize());
  end
endmodule

class fp_cls #(parameter p = 2, type T = int);
endclass
