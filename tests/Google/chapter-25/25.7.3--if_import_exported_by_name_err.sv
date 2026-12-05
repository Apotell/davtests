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
:name: if_import_exported_by_name_err
:description: a modport imports a module-exported task by name only
:should_fail_because: a modport that imports a subroutine from another module shall use a full prototype
:tags: 25.7.3
*/

interface simple_bus;
  modport target (export Read);
  modport initiator (import Read);
endinterface : simple_bus

module memMod (simple_bus.target a);
  task a.Read;
  endtask
endmodule

module top;
  simple_bus sb_intf();
  memMod mem(sb_intf);
endmodule
