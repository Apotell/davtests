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
:name: udp_initial_delay_err
:description: a delay in a UDP initial statement
:should_fail_because: delays are not permitted in a UDP initial statement
:tags: 29.7
*/

primitive init_delay (output reg q, input a);
  initial #1 q = 1'b1;
  table
    0 : ? : 1 ;
  endtable
endprimitive
