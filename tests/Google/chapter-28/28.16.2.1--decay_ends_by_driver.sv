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
:name: decay_ends_by_driver
:description: a charge decay ended by the driver turning on again and propagating an x
:tags: 28.16.2.1 28.16.2.2 28.7
*/

// Checks in this file:
//   CHK1: a trireg with a charge decay time of 50
//   CHK2: the nmos driver
//   CHK3: the driver turns off, then on with an x, before the decay time elapses

module top;
  logic data, gate;
  // CHK1
  trireg (medium) #(0, 0, 50) cap;
  // CHK2
  nmos n(cap, data, gate);
  // CHK3
  initial begin
    data = 1'b1;
    gate = 1'b1;
    #10 gate = 1'b0;
    #20 data = 1'bx;
    gate = 1'b1;
  end
endmodule
