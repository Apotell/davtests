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
:name: output_net_type_err
:description: A UDP output declared with a net type is a syntax error
:should_fail_because: a UDP output declaration has no net type
:tags: 29.3.1 29.3.2 A.5.2
*/

// Checks in this file:
//   ERR: output wire y

primitive p (y, a); output wire y; input a; table 0 : 0 ; endtable endprimitive // ERR
