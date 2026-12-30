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
:name: row_without_colon_err
:description: A UDP table row without the colon before its output field is a syntax error
:should_fail_because: the input fields are separated from the output field by a colon
:tags: 29.3.4 A.5.3
*/

// Checks in this file:
//   ERR: the row 0 1 has no colon

primitive p (output y, input a); table 0 1 ; endtable endprimitive // ERR
