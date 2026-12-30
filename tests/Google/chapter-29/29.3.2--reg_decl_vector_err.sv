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
:name: reg_decl_vector_err
:description: A UDP reg declaration with a packed range is a syntax error
:should_fail_because: the reg of a UDP output is scalar
:tags: 29.3.1 29.3.2 A.5.2
*/

// Checks in this file:
//   ERR: reg [1:0] q

primitive p (q, a); output q; reg [1:0] q; input a; table 0 : ? : 0 ; endtable endprimitive // ERR
