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
:name: initial_before_port_decls_err
:description: A UDP initial statement before the port declarations of a non-ANSI UDP is a syntax error
:should_fail_because: the UDP initial statement is part of the UDP body, after the port declarations
:tags: 29.3.3 29.7 A.5.1 A.5.3
*/

// Checks in this file:
//   ERR: the initial statement comes before output q; reg q; input d;

primitive p (q, d); initial q = 1; output q; reg q; input d; table b : ? : - ; endtable endprimitive // ERR
