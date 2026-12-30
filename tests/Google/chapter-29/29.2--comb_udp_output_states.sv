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
:name: comb_udp_output_states
:description: Combinational UDP outputs in the three supported states 0, 1 and x (also written X)
:tags: 29.2 29.3.6
*/

// Checks in this file:
//   CHK1: the outputs 0, 1, x and X

// CHK1
primitive comb_states (y, a, b);
  output y;
  input a, b;
  table
    0 0 : 0 ;
    1 1 : 1 ;
    0 1 : x ;
    1 0 : X ;
  endtable
endprimitive
