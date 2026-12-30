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
:name: seq_b_and_question_state
:description: b, B and ? in the input and current state fields of a sequential UDP
:tags: 29.3.6 29.5 A.5.3
*/

// Checks in this file:
//   CHK1: b in an input field
//   CHK2: B in the current state field
//   CHK3: ? in the current state field

primitive u_hold (output reg q, input clk, d);
  table
    0 b : ? : - ; // CHK1
    0 x : B : - ; // CHK2
    1 0 : ? : 0 ; // CHK3
    1 1 : ? : 1 ; // CHK3
  endtable
endprimitive // END_U_HOLD
