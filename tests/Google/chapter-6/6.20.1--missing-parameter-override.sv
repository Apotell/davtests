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

// IEEE 1800-2023 Sec 6.20.1: "If no default value is specified for a parameter of a design element,
// then an overriding parameter value shall be specified in every instantiation of the design element."
// Sec 8.25: the same for a parameterized class; every use of its name is a specialization.

// No defaults: legal in a parameter port list (Annex A).
module sub #(parameter int W, parameter type T);
endmodule

interface I #(int K);
endinterface

class C #(int N);
  C next;                    // legal: names the enclosing specialization
endclass

class D extends C;           // N needs a value
endclass

package pkg;
  class P #(int M);
  endclass
endpackage

// Legal: an interface port matches an instance of any specialization.
module m(I i);
endmodule

module top;
  sub s1();                  // W and T need a value
  sub #(4) s2();             // T needs a type
  sub #(.T(int)) s3();       // W needs a value
  sub #(4, int) s4();        // legal
  I i1();                    // K needs a value
  I #(1) i2();               // legal
  m m1(i2);                  // legal
  C h1;                      // N needs a value
  C #(3) h2;                 // legal
  typedef C c_t;             // N needs a value
  pkg::P p1;                 // M needs a value
endmodule

// Legal: a branch of a conditional generate construct may never be instantiated (Sec 27.5), and
// only an instantiation needs the value.
module sub_abstract();
  if (0) sub not_used();
endmodule

// Illegal: a local parameter cannot be overridden by a parameter value assignment or a defparam
// (6.20.4), and a type parameter cannot be the target of a defparam (6.20.3).
typedef logic [3:0] ovr_t;
module ovr_sub #(type T = int, int P = 1);
  localparam int L = 2;
endmodule
module ovr_top();
  ovr_sub u1();
  ovr_sub #(.L(5)) u2();
  ovr_sub u3();
  defparam u1.T = ovr_t;
  defparam u3.L = 7;
endmodule
