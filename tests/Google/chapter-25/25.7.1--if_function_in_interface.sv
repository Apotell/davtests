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
:name: if_function_in_interface
:description: a function defined in an interface is called through an interface port
:tags: 25.7.1
*/

interface simple_bus;
  logic [7:0] data;
  function logic parity(input logic [7:0] d);
    return ^d;
  endfunction : parity
endinterface : simple_bus

module memMod (simple_bus a);
  logic p;
  assign p = a.parity(a.data);
endmodule

module top;
  simple_bus sb_intf();
  memMod mem(sb_intf);
endmodule
