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
:name: if_param_prototype_width_mismatch_err
:description: a modport import prototype sized by a parameter does not match the width of the task definition
:should_fail_because: the argument types of a prototype shall match the subroutine declaration; logic [AWIDTH-1:0] with AWIDTH = 8 does not match logic [3:0]
:tags: 25.8
*/

interface simple_bus #(AWIDTH = 8);
  modport initiator (import task Read(input logic [AWIDTH-1:0] raddr));
  task Read(input logic [3:0] raddr);
  endtask
endinterface : simple_bus

module top;
  simple_bus sb_intf();
endmodule
