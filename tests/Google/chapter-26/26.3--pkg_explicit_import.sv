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
:name: pkg_explicit_import
:description: a module explicitly imports a package type, a package type parameter and a package function and uses them unqualified
:tags: 26.3
*/

package ComplexPkg;
  typedef struct {
    shortreal i, r;
  } Complex;

  parameter type Scalar = shortreal;

  function Complex add(Complex a, b);
    add.r = a.r + b.r;
    add.i = a.i + b.i;
  endfunction
endpackage

module top;
  import ComplexPkg::Complex;
  import ComplexPkg::add;
  import ComplexPkg::Scalar;
  Complex a, b;
  Complex s = add(a, b);
  Scalar m;
endmodule

module top2;
  import ComplexPkg::*;
  localparam int W = $bits(Scalar);
endmodule
