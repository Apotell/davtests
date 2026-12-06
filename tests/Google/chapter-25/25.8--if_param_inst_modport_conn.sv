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
:name: if_param_inst_modport_conn
:description: a module is connected to a modport of an interface instance with an overridden parameter
:tags: 25.8
*/

interface simple_bus #(DWIDTH = 8);
  logic [DWIDTH-1:0] data;
  modport target (ref data);
endinterface : simple_bus

module memMod (interface a);
endmodule

module top;
  simple_bus #(.DWIDTH(16)) wide_intf();
  memMod memW(wide_intf.target);
endmodule
