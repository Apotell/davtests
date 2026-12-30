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
:name: udp_nested_in_udp_err
:description: A UDP definition inside another UDP definition is a syntax error
:should_fail_because: a UDP body holds only an optional initial statement and a table, not a UDP definition
:tags: 29.3 A.5.1 A.5.3
*/

// Checks in this file:
//   ERR: a UDP definition inside another one

primitive outer (y, a); output y; input a; table 0 : 0 ; endtable primitive inner (z, b); output z; input b; table 0 : 0 ; endtable endprimitive endprimitive // ERR
