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
:name: fig28_6_bufif_x_control
:description: the circuit of Figure 28-6: a bufif1 fed by St1 and a bufif0 fed by We0, both with control x
:tags: 28.12.2 28.6
*/

// Checks in this file:
//   CHK1: the data signals St1 and We0
//   CHK2: the three-state drivers with the unknown control ctl

module top;
  logic one = 1'b1, zero = 1'b0, ctl = 1'bx;
  wire st1, we0, sth, stl;
  // CHK1
  buf (strong0, strong1) ds(st1, one);
  buf (weak0, weak1) dw(we0, zero);
  // CHK2
  bufif1 b1(sth, st1, ctl);
  bufif0 b0(stl, we0, ctl);
endmodule
