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
:name: seq_current_state_transition_err
:description: A transition in the current state field of a sequential UDP is a syntax error
:should_fail_because: a transition is only permitted in an input field
:tags: 29.3.6 A.5.3
*/

// Checks in this file:
//   ERR: a transition in the current state field of a sequential UDP

primitive p (output reg q, input clk, d); table 1 0 : (01) : 0 ; endtable endprimitive // ERR
