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
:name: udp_end_label_mismatch_err
:description: endprimitive followed by a name other than the UDP's is an error
:should_fail_because: the end label differs from the UDP name
:tags: 29.3 9.3.4
*/

// Checks in this file:
//   CHK: the UDP u_lbl
//   ERR: its end label names u_other

// CHK
primitive u_lbl (y, a);
  output y;
  input a;
  table
    0 : 0 ;
    1 : 1 ;
  endtable
endprimitive : u_other // ERR
