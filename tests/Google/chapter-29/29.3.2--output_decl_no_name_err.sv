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
:name: output_decl_no_name_err
:description: A UDP output declaration without a port name is a syntax error
:should_fail_because: the output port declaration is followed by one output port name
:tags: 29.3.2 A.5.2
*/

// Checks in this file:
//   ERR: the output declaration names no port

primitive p (y, a); output ; input a; table 0 : 0 ; endtable endprimitive // ERR
