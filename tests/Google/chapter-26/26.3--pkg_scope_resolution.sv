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
:name: pkg_scope_resolution
:description: a module uses a package type and function through the package scope resolution operator; declarations of a package referenced from another package and from a checker, by import and by fully resolved name; sequences, properties and checkers reached through explicit imports
:tags: 26.3 26.2
*/

package ComplexPkg;
  typedef struct {
    shortreal i, r;
  } Complex;

  function Complex mul(Complex a, b);
    mul.r = (a.r * b.r) - (a.i * b.i);
    mul.i = (a.r * b.i) + (a.i * b.r);
  endfunction
endpackage

module top;
  ComplexPkg::Complex a, b;
  ComplexPkg::Complex cout = ComplexPkg::mul(a, b);
endmodule

// Sec 26.2: declarations of a package referenced from another package and from a checker
package p;
  typedef logic [3:0] T;
  parameter int W = 4;
  function automatic int f(int x);
    return x + 1;
  endfunction
  property pr(a);
    a;
  endproperty
  sequence sq(a);
    a;
  endsequence
  checker ck(logic a, logic clk);
    assert property (@(posedge clk) a);
  endchecker
endpackage

package q;
  import p::W;
  p::T qv;
  int qi = p::f(W);
endpackage

checker uck(logic a, logic clk);
  import p::*;
  T cv;
  int ci = p::f(W);
  assert property (@(posedge clk) sq(a));
endchecker

module m(input logic clk, input logic a);
  import p::sq;
  import p::pr;
  import p::ck;
  assert property (@(posedge clk) sq(a));
  assert property (@(posedge clk) pr(a));
  ck c(a, clk);
endmodule
