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
:name: if_localparam_via_virtual_modport
:description: an interface localparam is read through a virtual interface with a modport that cannot list it
:tags: 25.10
*/

interface ebus_i;
  logic Q;
  localparam True = 1;
  modport mp (input Q);
endinterface : ebus_i

module top;
  virtual ebus_i.mp v;
  int t;
  initial t = v.True;
endmodule
