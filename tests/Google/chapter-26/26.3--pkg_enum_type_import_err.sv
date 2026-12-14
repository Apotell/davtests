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
:name: pkg_enum_type_import_err
:description: importing an enum type does not import its literals: FALSE resolves to the literal of another package
:should_fail_because: FALSE refers to the bool_t literal imported from p, which cannot be assigned to a teeth_t variable
:tags: 26.3 6.19.4
*/

package p;
  typedef enum { FALSE, TRUE } bool_t;
endpackage

package q;
  typedef enum { ORIGINAL, FALSE } teeth_t;
endpackage

module top1;
  import p::*;
  import q::teeth_t;

  teeth_t myteeth;

  initial begin
    myteeth = q::FALSE;
    myteeth = FALSE;
  end
endmodule

module m;
  typedef enum {A, B} e1_t;
  typedef enum {C, D} e2_t;
  typedef e1_t e3_t;
  e1_t a;
  e2_t v;
  e3_t w;
  initial begin
    v = a;
    v = A;
    v = e2_t'(A);
    w = A;
  end
endmodule
