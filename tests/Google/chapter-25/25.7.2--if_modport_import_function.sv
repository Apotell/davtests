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
:name: if_modport_import_function
:description: a modport imports an interface function by name
:tags: 25.7.2
*/

interface simple_bus;
  logic [7:0] data;
  modport target (input data, import parity);
  function logic parity(input logic [7:0] d);
    return ^d;
  endfunction
endinterface : simple_bus

module memMod (simple_bus.target a);
  logic p;
  assign p = a.parity(a.data);
endmodule

module top;
  simple_bus sb_intf();
  memMod mem(sb_intf);
endmodule
