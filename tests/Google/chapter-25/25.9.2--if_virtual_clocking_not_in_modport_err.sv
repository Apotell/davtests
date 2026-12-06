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
:name: if_virtual_clocking_not_in_modport_err
:description: a clocking block is accessed through a virtual interface whose modport does not list it
:should_fail_because: through a virtual interface with a selected modport only the objects listed in that modport are accessible; modport TB does not list clocking sb
:tags: 25.9.2
*/

interface A_Bus (input logic clk);
  wire req;
  clocking sb @(posedge clk);
    output req;
  endclocking
  modport TB (output req);
endinterface : A_Bus

module top;
  task request(virtual A_Bus.TB s);
    s.sb.req <= 1;
  endtask
endmodule
