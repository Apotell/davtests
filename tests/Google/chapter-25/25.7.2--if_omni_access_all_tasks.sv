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
:name: if_omni_access_all_tasks
:description: a module connected without a modport calls the tasks imported by every modport
:tags: 25.7.2
*/

interface simple_bus (input logic clk);
  logic [1:0] mode;
  modport target (input clk, mode, import targetRead);
  modport initiator (input clk, output mode, import initiatorRead);
  task initiatorRead;
  endtask
  task targetRead;
  endtask
endinterface : simple_bus

module omniMod (simple_bus b);
  always @(posedge b.clk)
    if (b.mode[0]) b.initiatorRead;
    else b.targetRead;
endmodule

module top;
  logic clk = 0;
  simple_bus sb_intf(clk);
  omniMod omni(sb_intf);
endmodule
