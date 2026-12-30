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

// A type reference in a variable declaration without the var keyword (IEEE 1800-2023 Sec 6.23).

module top;
  logic [3:0] a;
  type(a) b;
  var type(a) c;
  wire type(a) d;
  initial begin
    type(a) e;
    var type(a) f;
  end
endmodule

// The operand of a type operator shall not contain a hierarchical reference or a reference to an
// element of a dynamic object (6.23). Its expression is not evaluated.
module tref_sub;
  int v;
endmodule
module tref_top;
  class K;
    int f;
  endclass
  tref_sub u();
  int i;
  int dyn[];
  K obj;
  var type(u.v) h;
  var type(dyn[0]) e;
  var type(obj.f) m;
  var type(i++) f;
endmodule
