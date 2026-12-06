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
:name: if_extern_task_multi_export_err
:description: a task declared extern without forkjoin is exported by two module instances
:should_fail_because: only a task declared extern forkjoin may be exported by more than one module
:tags: 25.7.4
*/

interface simple_bus;
  extern task Ping(input int v);
  modport target (export Ping);
endinterface : simple_bus

module pingMod (simple_bus.target a);
  task a.Ping(input int v);
  endtask
endmodule

module top;
  simple_bus sb_intf();
  pingMod p1(sb_intf);
  pingMod p2(sb_intf);
endmodule
