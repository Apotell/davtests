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
:name: if_multi_export_no_forkjoin_err
:description: two module instances export the same task without an extern forkjoin declaration
:should_fail_because: more than one module shall not export the same task name unless the task is declared extern forkjoin in the interface
:tags: 25.7.4
*/

interface simple_bus;
  int targets;
  modport target (ref targets, export task countTargets());
endinterface : simple_bus

module memMod (simple_bus.target a);
  task a.countTargets();
    a.targets++;
  endtask
endmodule

module top;
  simple_bus sb_intf();
  memMod mem1(sb_intf);
  memMod mem2(sb_intf);
endmodule
