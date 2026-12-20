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
:name: gate_three_state
:description: bufif0, bufif1, notif0 and notif1 three-state gates
:tags: 28.6
*/

// Checks in this file:
//   CHK1: LRM bufif1 bf1 (outw, inw, controlw)
//   CHK2: the other three-state gates with one, two and three delays
//   CHK3: a drive strength on a three-state gate

module top;
  wire outw, inw, controlw;
  // CHK1
  bufif1 bf1 (outw, inw, controlw);
  // CHK2
  bufif0 #3 bf0 (outw, inw, controlw);
  notif1 #(3, 7) nf1 (outw, inw, controlw);
  notif0 #(3, 7, 13) nf0 (outw, inw, controlw);
  // CHK3
  bufif1 (weak0, pull1) #(1, 2, 3) sbf (outw, inw, controlw);
endmodule
