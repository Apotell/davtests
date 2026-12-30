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
:name: seq_x_symbol_fields
:description: x and X in the input, current state and next state fields of a sequential UDP
:tags: 29.3.6 29.5 A.5.3
*/

// Checks in this file:
//   CHK1: x and X in an input field
//   CHK2: x in the current state field
//   CHK3: x in the next state field
//   CHK4: X in the current state and next state fields

primitive u_x (output reg q, input a, c);
  table
    x 0 : 0 : 0 ; // CHK1
    X 1 : 1 : 1 ; // CHK1
    0 0 : x : 0 ; // CHK2
    1 1 : ? : x ; // CHK3
    1 0 : X : X ; // CHK4
  endtable
endprimitive // END_U_X
