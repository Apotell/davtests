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
:name: ansi_header_with_port_decl_err
:description: A port declaration after an ANSI UDP header is a syntax error
:should_fail_because: an ANSI UDP header is followed by the state table
:tags: 29.3.1 A.5.1
*/

// Checks in this file:
//   ERR: a port declaration follows the ANSI header

primitive p (output y, input a); input c; table 0 : 0 ; endtable endprimitive // ERR
