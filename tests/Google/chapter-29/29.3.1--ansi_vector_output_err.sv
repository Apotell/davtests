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
:name: ansi_vector_output_err
:description: A vector output in an ANSI UDP header is a syntax error
:should_fail_because: all ports of a UDP shall be scalar
:tags: 29.3.1 A.5.1
*/

// Checks in this file:
//   ERR: the output y has a packed range

primitive p (output [1:0] y, input a); table 0 : 0 ; endtable endprimitive // ERR
