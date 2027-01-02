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

// Classes and interface classes extending or implementing the wrong kind of type (IEEE 1800-2023 Sec 8.26).

interface class IA;
  pure virtual function void f();
endclass
interface class IB extends IA;
endclass
class Base;
endclass
class Good extends Base implements IA;
  virtual function void f(); endfunction
endclass
class BadExtends extends IA;
endclass
interface class BadIfc extends Base;
endclass
class BadImpl implements Base;
endclass
class P #(type T = IA) implements T;
endclass
interface class Q #(type T = IA) extends T;
endclass
class R #(type T = Base) extends T;
endclass

// Sec 8.26.4: "An interface class shall be declared before it is implemented or extended"; a forward
// typedef before the use does not declare it.
typedef interface class IFwd;
class ImplFwd implements IFwd;
endclass
interface class IFwdB extends IFwd;
endclass
interface class IFwd;
endclass
// Legal: the definition comes first, and a forward typedef after it changes nothing (Sec 6.18).
interface class ILater;
endclass
typedef interface class ILater;
class ImplLater implements ILater;
endclass
// Sec 8.21: a non-abstract class that extends an abstract class implements its pure virtual methods.
virtual class Abs;
  pure virtual function void p();
endclass
class NoImpl extends Abs;
endclass
virtual class StillAbs extends Abs;
endclass
class WithImpl extends Abs;
  virtual function void p(); endfunction
endclass
// Sec 8.26: a non-abstract class implements every method of its interface classes. Sec 8.26.7: a
// virtual class implements them or redeclares them pure virtual.
interface class IG;
  pure virtual function void g();
endclass
class MissG implements IG;
endclass
virtual class PartG implements IG;
endclass
virtual class RedeclG implements IG;
  pure virtual function void g();
endclass
// Sec 8.26.8: a default in an interface class method is a constant expression, with the same value in
// every implementing class.
interface class ID;
  pure virtual function void f(int a = $urandom);
  pure virtual function void h(int a = 1);
endclass
class DefImpl implements ID;
  virtual function void f(int a = 0); endfunction
  virtual function void h(int a = 2); endfunction
endclass
class DefOk implements ID;
  virtual function void f(int a = 0); endfunction
  virtual function void h(int a = 1); endfunction
endclass
