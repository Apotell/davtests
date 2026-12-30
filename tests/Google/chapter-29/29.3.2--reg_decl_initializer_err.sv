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
:name: reg_decl_initializer_err
:description: A separate UDP reg declaration with an initial value is a syntax error
:should_fail_because: a UDP reg declaration has no initializer
:tags: 29.3.2 29.3.3 A.5.2
*/

// Checks in this file:
//   ERR: reg q = 1'b0

primitive p (q, a); output q; reg q = 1'b0; input a; table 0 : ? : 0 ; endtable endprimitive // ERR
