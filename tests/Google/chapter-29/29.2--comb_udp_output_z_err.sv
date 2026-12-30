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
:name: comb_udp_output_z_err
:description: A z output in a combinational UDP row is a syntax error
:should_fail_because: z is not a supported UDP output state
:tags: 29.2 29.3.5 A.5.3
*/

// Checks in this file:
//   ERR: a row with the output z

primitive comb_z (y, a, b); output y; input a, b; table 0 0 : z ; 1 1 : 1 ; endtable endprimitive // ERR
