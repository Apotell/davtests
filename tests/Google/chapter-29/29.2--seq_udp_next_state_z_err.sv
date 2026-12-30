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
:name: seq_udp_next_state_z_err
:description: A Z next state in a sequential UDP row is a syntax error
:should_fail_because: z is not a supported UDP output state
:tags: 29.2 29.3.5 A.5.3
*/

// Checks in this file:
//   ERR: a row with the next state Z

primitive seq_z (q, clk, d); output q; reg q; input clk, d; table r 0 : ? : Z ; r 1 : ? : 1 ; endtable endprimitive // ERR
