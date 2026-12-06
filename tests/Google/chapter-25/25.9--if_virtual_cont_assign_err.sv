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
:name: if_virtual_cont_assign_err
:description: a member of a virtual interface is read in a continuous assignment
:should_fail_because: components of a virtual interface can only be used in procedural statements, not in continuous assignments
:tags: 25.9
*/

interface SBus;
  logic req;
endinterface : SBus

module top;
  SBus s();
  virtual SBus v = s;
  logic r;
  assign r = v.req;
endmodule
