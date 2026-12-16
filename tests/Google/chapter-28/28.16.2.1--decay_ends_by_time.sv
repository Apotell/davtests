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
:name: decay_ends_by_time
:description: a charge decay that runs for the full charge decay time
:tags: 28.16.2.1 28.16.2.2 28.8
*/

// Checks in this file:
//   CHK1: a trireg with a charge decay time of 20
//   CHK2: the tranif1 between the source and the trireg
//   CHK3: the switch stays off longer than the decay time

module top;
  logic d, en;
  wire src;
  // CHK1
  trireg (large) #(2, 3, 20) cap;
  // CHK2
  tranif1 t(cap, src, en);
  assign src = d;
  // CHK3
  initial begin
    d = 1'b0;
    en = 1'b1;
    #5 en = 1'b0;
    #40 en = 1'b1;
  end
endmodule
