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
:name: delayed_net_drivers
:description: a tri net with a net delay driven by gates and a continuous assignment with delays of their own
:tags: 28.16 28.6 10.3.3
*/

// Checks in this file:
//   CHK1: the net delay of bus
//   CHK2: gate drivers of bus with their own delays
//   CHK3: an assignment to bus with its own delay

module top;
  wire a, en;
  // CHK1
  tri #(1, 2, 3) bus;
  // CHK2
  bufif1 #(4, 5, 6) d1(bus, a, en);
  bufif0 #(7, 8, 9) d2(bus, a, en);
  // CHK3
  assign #10 bus = a;
endmodule
