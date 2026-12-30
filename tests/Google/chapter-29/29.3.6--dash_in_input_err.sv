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
:name: dash_in_input_err
:description: A - in an input field of a UDP row is a syntax error
:should_fail_because: - is permitted only in the output field of a sequential UDP
:tags: 29.3.6 A.5.3
*/

// Checks in this file:
//   ERR: a - in an input field of a UDP row

primitive p (output y, input a, c); table - 0 : 1 ; endtable endprimitive // ERR
