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
:name: if_forkjoin_prototype_mismatch_err
:description: a module defines an extern forkjoin task with an argument type that does not match the prototype
:should_fail_because: the argument types of a subroutine defined in a module shall match its extern forkjoin prototype
:tags: 25.7.4
*/

interface simple_bus;
  extern forkjoin task Read(input logic [7:0] raddr);
  modport target (export Read);
endinterface : simple_bus

module memMod (simple_bus.target a);
  task a.Read(input string raddr);
  endtask
endmodule

module top;
  simple_bus sb_intf();
  memMod mem1(sb_intf);
  memMod mem2(sb_intf);
endmodule
