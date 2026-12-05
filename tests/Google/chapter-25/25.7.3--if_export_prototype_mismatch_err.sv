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
:name: if_export_prototype_mismatch_err
:description: a module defines an exported task that does not match the modport export prototype
:should_fail_because: if the modport contains an exported subroutine prototype and the subroutine defined in the module does not exactly match that prototype, an elaboration error shall occur
:tags: 25.7.3
*/

interface simple_bus;
  modport target (export task Read(input logic [7:0] raddr));
endinterface : simple_bus

module memMod (simple_bus.target a);
  task a.Read(input int raddr);
  endtask
endmodule

module top;
  simple_bus sb_intf();
  memMod mem(sb_intf);
endmodule
