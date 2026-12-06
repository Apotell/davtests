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
:name: if_virtual_clocking_drive
:description: a clocking block output is driven through a virtual interface without modports
:tags: 25.9.1
*/

interface SyncBus (input logic clk);
  wire b;
  clocking sb @(posedge clk);
    output b;
  endclocking
endinterface : SyncBus

module top;
  task do_it(virtual SyncBus v);
    v.sb.b <= 0;
  endtask
endmodule
