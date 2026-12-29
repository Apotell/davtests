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
:name: constructor_default_arguments
:description: the default keyword in constructor argument lists, super.new and extends, legal and illegal uses
:should_fail_because: each line marked ILLEGAL breaks a rule on the default keyword
:tags: 8.3 8.17
*/

class Base;
  string name;
  local int m_id;
  function new(string name, output int id);
    this.name = name;
    id = m_id++;
  endfunction
endclass

class A extends Base;
  function new(default);
  endfunction
endclass

class B extends Base;
  int size;
  function new(int size, default);
    super.new(default);
    this.size = size;
  endfunction
endclass

class C extends B;
  bit enable;
  function new(default, bit enable);
    super.new(default);
    this.enable = enable;
  endfunction
endclass

class A2 extends Base(default);
endclass

class B2 extends Base(default);
  int size;
  function new(int size, default);
    this.size = size;
  endfunction
endclass

class D1 extends Base;
  function new(default, default); endfunction           // ILLEGAL: default twice
endclass

class D2 extends Base;
  function new(string name, default); endfunction       // ILLEGAL: name is an argument of Base::new
endclass

class D3 extends Base;
  function new(); super.new(default); endfunction       // ILLEGAL: no default in the argument list
endclass

class D4 extends Base(default);
  int s;
  function new(int s); this.s = s; endfunction          // ILLEGAL: no default in the argument list
endclass
