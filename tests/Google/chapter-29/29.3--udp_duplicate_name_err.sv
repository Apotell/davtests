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
:name: udp_duplicate_name_err
:description: Two UDP definitions with the same name are an error
:should_fail_because: two UDPs have the same name
:tags: 29.3 3.13
*/

// Checks in this file:
//   CHK: the first definition
//   ERR: a second definition with the same name
//   FIRST: the first definition (the other place the error may be reported)

// CHK
primitive u_dup (y, a); output y; input a; table 0 : 0 ; endtable endprimitive // FIRST
primitive u_dup (y, a); output y; input a; table 1 : 1 ; endtable endprimitive // ERR
