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
:name: trireg_drivers_off
:description: trireg nets whose drivers turn off, and a trireg with no driver
:tags: 28.16.2 28.16.2.1 28.6
*/

// Checks in this file:
//   CHK1: a trireg driven by a three-state gate
//   CHK2: a trireg driven by an assignment that turns to z
//   CHK3: a trireg with no driver
//   CHK4: the drivers turn off

module top;
  logic d = 1'b0, en = 1'b0;
  // CHK1
  trireg #(3, 4, 40) t1;
  bufif0 g(t1, d, en);
  // CHK2
  trireg (small) #(1, 1, 15) t2;
  assign t2 = en ? 1'bz : d;
  // CHK3
  trireg (large) #(0, 0, 10) t3;
  // CHK4
  initial #10 en = 1'b1;
endmodule
