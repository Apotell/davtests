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
:name: seq_udp_reg_is_output
:description: With output q; reg q; the internal state of a sequential UDP is its output: the initial statement assigns the output declaration
:tags: 29.2 29.3.2 29.3.3 37.36
*/

// Checks in this file:
//   CHK1: output q; reg q; (two declarations of the one output)
//   CHK2: the initial statement assigns the output

// CHK1
primitive sr_latch (q, s, r);
  output q;
  reg q;
  input s, r;
  // CHK2
  initial q = 1'b0;
  table
    1 0 : ? : 1 ;
    0 1 : ? : 0 ;
    0 0 : ? : - ;
  endtable
endprimitive
