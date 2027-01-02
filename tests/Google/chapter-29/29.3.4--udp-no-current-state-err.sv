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
:name: udp_no_current_state_err
:description: a sequential UDP row without the current state field
:should_fail_because: a sequential UDP row has a current state field between the inputs and the output
:tags: 29.3.4
*/

primitive seq_no_state (output reg q, input clk, d);
  table
    (01) 0 : 0 ;
  endtable
endprimitive
