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
:name: if_hier_task_not_exported_err
:description: a module defines a task with a hierarchical name that is neither extern in the interface nor exported by the modport
:should_fail_because: subroutines defined in a module using a hierarchical name shall also be declared as extern in the interface or as export in a modport
:tags: 25.7.3
*/

interface simple_bus;
  logic req;
  modport target (input req);
endinterface : simple_bus

module memMod (simple_bus.target a);
  task a.Read;
  endtask
endmodule

module top;
  simple_bus sb_intf();
  memMod mem(sb_intf);
endmodule
