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
:name: seq_udp_next_states
:description: Sequential UDP next states 0, 1 and x, and the no-change symbol -
:tags: 29.2 29.3.6
*/

// Checks in this file:
//   CHK1: the next states 0, 1, x and -

// CHK1
primitive seq_states (q, a, b);
  output q;
  reg q;
  input a, b;
  table
    0 0 : ? : 0 ;
    1 1 : ? : 1 ;
    0 1 : ? : x ;
    1 0 : ? : - ;
  endtable
endprimitive
