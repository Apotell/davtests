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
:name: transition_value_pairs
:description: Transitions (vw) whose v and w are 0, 1, x, ? or b
:tags: 29.3.6 29.6 A.5.3
*/

// Checks in this file:
//   CHK: one transition (vw) per row, v and w from 0, 1, x, ? and b

primitive u_trans (output reg q, input clk, d);
  table
    (01) 0 : ? : 0 ; // CHK
    (01) 1 : ? : 1 ; // CHK
    (0x) ? : ? : x ; // CHK
    (x1) ? : ? : x ; // CHK
    (bx) ? : ? : x ; // CHK
    (?0) ? : ? : - ; // CHK
    (1b) ? : ? : - ; // CHK
    ? (??) : ? : - ; // CHK
  endtable
endprimitive // END_U_TRANS
