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
:name: transition_dash_err
:description: A - inside a transition (vw) is a syntax error
:should_fail_because: v and w of a transition are 0, 1, x, ? or b
:tags: 29.3.6 29.6 A.5.3
*/

// Checks in this file:
//   ERR: a - inside a transition (vw)

primitive p (output reg q, input clk, d); table (0-) 0 : ? : 1 ; endtable endprimitive // ERR
