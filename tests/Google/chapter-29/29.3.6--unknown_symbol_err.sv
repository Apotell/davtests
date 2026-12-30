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
:name: unknown_symbol_err
:description: A character that is not a table symbol in a UDP row is a syntax error
:should_fail_because: only the symbols of Table 29-1 are valid in a state table
:tags: 29.3.6 A.5.3
*/

// Checks in this file:
//   ERR: a character that is not a table symbol in a UDP row

primitive p (output y, input a, c); table t 0 : 1 ; endtable endprimitive // ERR
