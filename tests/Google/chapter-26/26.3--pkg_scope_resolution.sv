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
:description: a module uses a package type and function through the package scope resolution operator
:tags: 26.3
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
