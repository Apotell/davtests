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
:name: if_virtual_from_inst_modport_err
:description: an interface instance with a selected modport is assigned to a virtual interface without a modport
:should_fail_because: assignment from a selected modport to a virtual interface with no selected modport is illegal
:tags: 25.9
*/

interface PBus;
  logic [7:0] addr;
  modport phy (input addr);
endinterface : PBus

module top;
  PBus p();
  virtual PBus v;
  initial v = p.phy;
endmodule
