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

// Method specifiers :initial, :extends and :final, and a final class (IEEE 1800-2023 Sec 8.13, 8.20).
// Every declaration below is legal.

class base;
  function void f1(); endfunction
  virtual function void f2(); endfunction
  function :initial void i1(); endfunction
  virtual function :initial void i2(); endfunction
  function :final void n1(); endfunction
endclass
class derived extends base;
  function :initial void f1(); endfunction
  function :extends void f2(); endfunction
  function :initial :final void i3(); endfunction
  virtual function :extends :final void i2(); endfunction
endclass
class :final leaf extends derived;
endclass
