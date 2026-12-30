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
:name: seq_udp_level_latch
:description: A level-sensitive latch is a sequential UDP: each row has a current-state field
:tags: 29.2 29.5 37.36
*/

// Checks in this file:
//   CHK1: a level-sensitive sequential UDP
//   CHK2: an instance of it

// CHK1
primitive latch_udp (q, en, d);
  output q;
  reg q;
  input en, d;
  table
    // en d : q : q+
    1 0 : ? : 0 ;
    1 1 : ? : 1 ;
    0 ? : ? : - ;
  endtable
endprimitive

module top (input wire en, d, output wire q1);
  // CHK2
  latch_udp u1 (q1, en, d);
endmodule
