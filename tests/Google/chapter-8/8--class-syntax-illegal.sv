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
:name: class_syntax_illegal
:description: Clause 8 forms that the class syntax does not allow
:should_fail_because: a typed constructor call for a shallow copy, super.super, super.new after a statement and a class nested in an interface class
:tags: 8.12 8.15 8.26
*/

class sc_cls;
  int x;
  function void copy(sc_cls c1);
    sc_cls c2;
    c2 = sc_cls::new c1;              // 8.12: typed constructor call for a shallow copy
  endfunction
endclass

class sb_cls;
  int count;
  function new(int n); count = n; endfunction
endclass

class sm_cls extends sb_cls;
  function new(); super.new(1); endfunction
endclass

class sd_cls extends sm_cls;
  int y;
  function void f();
    y = super.super.count;            // 8.15: super.super
  endfunction
endclass

class sn_cls extends sb_cls;
  int z;
  function new();
    z = 1;
    super.new(2);                     // 8.15: super.new is not the first statement
  endfunction
endclass

interface class nc_if;
  class inner_cls;                    // 8.26: nested class in an interface class
  endclass
endclass
