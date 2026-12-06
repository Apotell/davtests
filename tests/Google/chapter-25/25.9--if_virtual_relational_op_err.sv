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
:name: if_virtual_relational_op_err
:description: two virtual interfaces are compared with a relational operator
:should_fail_because: only assignment, equality and inequality are allowed on virtual interface variables
:tags: 25.9
*/

interface SBus;
  logic req;
endinterface : SBus

module top;
  virtual SBus v1, v2;
  bit less;
  initial less = (v1 < v2);
endmodule
