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
:name: unnamed_instances
:description: unnamed instances of each gate and switch category, with and without strength and delay
:tags: 28.3.4
*/

// Checks in this file:
//   CHK1: unnamed gates: and, buf, notif0 (with strength and delay), pulldown
//   CHK2: unnamed switches: pmos, rcmos, tranif1, rtran
//   CHK3: a named and an unnamed and gate on the same nets

module top;
  wire o1, o2, o3, o4, o5, o6, a, b, en, nc, pc, io1, io2, io3, io4;
  // CHK1
  and (o1, a, b);
  buf (o2, a);
  notif0 (weak0, weak1) #(1, 2) (o3, a, en);
  pulldown (o4);
  // CHK2
  pmos (o5, a, en);
  rcmos (o6, a, nc, pc);
  tranif1 (io1, io2, en);
  rtran (io3, io4);
  // CHK3
  and named(o1, a, b);
endmodule
