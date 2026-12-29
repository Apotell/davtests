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
:name: composite_type_forms
:description: a packed array of an enum, a type reference as a casting type, a type selected from a class specialization, and a type parameter restricted to enum types
:should_fail_because: the override of the restricted type parameter with int does not conform to enum
:tags: 6.19 6.20.3 6.23 6.24.1 6.25
*/

typedef enum {X0, X1} e_t;

class pc #(parameter int W = 1);
  typedef logic [W-1:0] word_t;
endclass

module pe #(parameter type enum ET = e_t) ();
endmodule

module top;
  enum bit {BA, BB} [3:0] pe4;
  logic [3:0] a4;
  logic [7:0] c8;
  pc #(8)::word_t pw;
  initial c8 = type(c8)'(a4);
  pe u_ok();
  pe #(.ET(int)) u_bad();
endmodule
