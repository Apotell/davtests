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

// IEEE 1800-2023 Sec 8.10: a static method may use the static properties and call the static
// methods of its class, but "access to non-static members or to the special this handle within
// the body of a static method is illegal". A static method is not a method with static lifetime:
// "static task t1()" has automatic lifetime. Sec 8.24: the static qualifier of an extern method is
// written on its prototype only.
module top;
  class Base;
    int b;
    static int sb;
  endclass

  class C extends Base;
    int x;
    static int sx;
    event e;
    function void nm(); endfunction
    static function void sm(); endfunction
    static task t1(); endtask
    task t3(); endtask
    static function void f();
      int loc;
      loc = sx + sb;
      sm();
      x = 1;
      b = 2;
      nm();
      this.x = 3;
      ->e;
    endfunction
    extern static function void g();
    extern function void h();
  endclass

  function void C::g();
    x = 4;
  endfunction

  function void C::h();
    x = 5;
  endfunction
endmodule
// Sec 8.7: a constructor cannot be static or virtual. Sec 8.10: a static method cannot be virtual.
// Sec 8.11: this is used only in non-static methods, constraints, inline constraints and covergroups.
class Q1;
  static function new(); endfunction
endclass
class Q2;
  virtual function new(); endfunction
endclass
class Q3;
  int x;
  virtual static function void vs(); endfunction
  static int s = this.x;
endclass
// Sec 8.19: an instance constant (a const property without an initial value) cannot be static; a
// static global constant has its value.
class consts;
  static const int k;
  static const int g = 5;
  const int i;
  function new(); i = 1; endfunction
endclass
