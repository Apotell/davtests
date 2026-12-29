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
:name: literals_and_attributes_legal
:description: string literals cast to array types, structure and array literals typed by a prefix or keyed, attributes on a function call, an instance and a port connection
:tags: 5.9 5.10 5.11 5.12
*/

module child(input logic i);
endmodule

module top;
  typedef byte b3_t [3];
  typedef bit [23:0] p24_t;
  typedef struct {int a; shortreal b;} ab;
  typedef int triple [1:3];
  logic w, x;
  // 5.9: a string literal cast to an unpacked and to a packed array type
  b3_t u1 = b3_t'("hi0");
  p24_t u2 = p24_t'("hi1");
  // 5.10: a structure literal typed by a prefix, and one keyed by member names
  ab c1 = ab'{0, 0.0};
  ab c2 = '{a:1, b:1.0};
  // 5.11: an array literal typed by a prefix, and one keyed by a type
  triple r1 = triple'{0, 1, 2};
  triple r2 = '{int:5};
  // 5.12: attributes on a function call, a module instantiation and a port connection
  function int add(int p, int q); return p + q; endfunction
  int f1 = add (* mode = "cla" *) (1, 2);
  (* optimize_power = 0 *) child c_i (.i(w));
  child c_j ((* conn *) .i(x));
endmodule
