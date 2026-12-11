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
:name: if_modport_export_task
:description: a module defines the task that its modport exports
:tags: 25.7.3
*/

interface simple_bus;
  modport target (export Read);
endinterface : simple_bus

module memMod (simple_bus.target a);
  task a.Read;
  endtask
endmodule

// The modport exports Write with a full prototype, which memMod2 implements.
interface proto_bus;
  modport target (export task Write(input logic [7:0] waddr));
endinterface : proto_bus

module memMod2 (proto_bus.target a);
  task a.Write(input logic [7:0] waddr);
  endtask
endmodule

// The interface declares Fetch extern and the modport exports it by name; memMod3 implements it.
interface extern_bus;
  extern function int Fetch(input int addr);
  modport target (export Fetch);
endinterface : extern_bus

module memMod3 (extern_bus.target a);
  function int a.Fetch(input int addr);
    return addr;
  endfunction
endmodule

module top;
  simple_bus sb_intf();
  memMod mem(sb_intf);
  proto_bus pb_intf();
  memMod2 mem2(pb_intf);
  extern_bus eb_intf();
  memMod3 mem3(eb_intf);
endmodule
