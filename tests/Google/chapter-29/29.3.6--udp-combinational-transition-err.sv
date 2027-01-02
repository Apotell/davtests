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
:name: udp_combinational_transition_err
:description: a transition in a combinational UDP row
:should_fail_because: a combinational entry has level symbols only
:tags: 29.3.6 29.4
*/

primitive comb_trans (output o, input a, b);
  table
    (01) 0 : 1 ;
  endtable
endprimitive
