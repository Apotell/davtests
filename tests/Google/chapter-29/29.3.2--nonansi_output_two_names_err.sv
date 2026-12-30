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
:name: nonansi_output_two_names_err
:description: A non-ANSI UDP output declaration with two port names is a syntax error
:should_fail_because: the output port declaration is followed by one output port name
:tags: 29.3.2 A.5.2
*/

// Checks in this file:
//   ERR: the output declaration lists y and y2

primitive p (y, y2, a); output y, y2; input a; table 0 : 0 ; endtable endprimitive // ERR
