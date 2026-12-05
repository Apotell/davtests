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
:name: if_modport_prototype_mismatch_err
:description: a modport import prototype has more arguments than the interface task
:should_fail_because: the number and types of arguments in a prototype shall match the subroutine declaration
:tags: 25.7.2
*/

interface simple_bus;
  modport initiator (import task initiatorRead(input logic [7:0] raddr, input logic w));
  task initiatorRead(input logic [7:0] raddr);
  endtask
endinterface : simple_bus
