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
:name: override_specifiers
:description: the final specifier on classes and the initial, extends and final specifiers on methods, legal and illegal uses
:should_fail_because: each line marked ILLEGAL breaks a rule on the specifiers
:tags: 8.3 8.13 8.20
*/

virtual class fbase;
  function void f1(); endfunction
  virtual function void f2(); endfunction
  pure virtual function void f3();
endclass

class fa extends fbase;
  function :initial void f1(); endfunction              // OK: fbase::f1 is not virtual
  virtual function :extends :final void f2(); endfunction  // OK
  function :final void f4(); endfunction                // OK
  virtual function :extends void f3(); endfunction      // OK: f3 is pure virtual
  task :initial t1(); endtask                           // OK
endclass

class :final ftop;
endclass

class fbroken extends ftop;                             // ILLEGAL: ftop is final
endclass

class fb extends fa;
  function void f4(); endfunction                       // ILLEGAL: fa::f4 is final
endclass

class fv;
  virtual function void f2(); endfunction
endclass

class fc extends fv;
  virtual function :initial void f2(); endfunction      // ILLEGAL: initial on a virtual override
endclass

class fd extends fv;
  function :extends void f9(); endfunction              // ILLEGAL: f9 overrides no virtual method
endclass

virtual class fe;
  pure virtual function :final void p();                // ILLEGAL: final on a pure virtual method
endclass

class ff extends fv;
  virtual function :initial :extends void f2(); endfunction  // ILLEGAL: initial and extends
endclass

interface class fg_if;
  pure virtual function :initial void q();              // ILLEGAL: specifier in an interface class
endclass
