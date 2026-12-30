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
:name: seq_current_state_z_err
:description: A z in the current state field of a sequential UDP row is a syntax error
:should_fail_because: the z value in a table entry is illegal
:tags: 29.3.5 29.3.6 A.5.3
*/

// Checks in this file:
//   ERR: the current state z in the row 1 0 : z : 0

primitive p (output reg q, input a, b); table 1 0 : z : 0 ; endtable endprimitive // ERR
