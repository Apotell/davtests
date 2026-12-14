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
:name: enum_assign_contexts_err
:description: a value of another enum type, or an integer, needs a cast wherever it is assigned to an enum
:should_fail_because: each line marked error assigns a value not of the target's enum type without a cast
:tags: 6.19.4
*/

package p;
  typedef enum {A, B} e1_t;
  typedef enum {C, D} e2_t;
  function automatic e1_t f1();
    return A;
  endfunction
  function automatic e2_t f2();
    return A;  // error: an e1_t literal returned from an e2_t function
  endfunction
endpackage

module sub (input p::e2_t i, output p::e1_t o);
  assign o = p::A;
endmodule

module m;
  import p::*;
  typedef struct packed { e2_t f; } s_t;
  e1_t a;
  e2_t arr[2];
  e1_t a_arr[2];
  s_t s;
  e2_t init_bad = A;  // error: initializer
  e2_t init_ok = C;
  localparam e2_t P_BAD = B;  // error: parameter value
  localparam e2_t P_OK = D;
  e2_t w_bad;
  e2_t w_ok;
  e2_t o_bad;
  assign w_bad = a;  // error: continuous assignment
  assign w_ok = C;
  sub u_bad (.i(A), .o(o_bad));  // error: e1_t into input i, e1_t output o into o_bad
  task automatic t(input e2_t x, output e2_t y);
    y = x;
  endtask
  initial begin
    e2_t v;
    e1_t r;
    bit c;
    v = c ? C : A;  // error: a branch of another enum type
    v = c ? C : D;
    v = f1();  // error: a function returning e1_t
    v = f2();
    v = a_arr[0];  // error: an element of an e1_t array
    v = arr[0];
    s.f = A;  // error: an e2_t struct member
    t(A, v);  // error: e1_t into input x
    t(C, r);  // error: e2_t output y into r
  end
endmodule
