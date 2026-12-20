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
:name: enable_gate_list
:description: lists of bufif/notif instances share one drive strength and one delay3
:tags: 28.3 28.6
*/

// Checks in this file:
//   CHK1: bufif0 list with strength (pull0, weak1) and three delays
//   CHK2: bufif1 list with strength (strong1, supply0), first instance unnamed
//   CHK3: notif0 list with one delay and no strength
//   CHK4: notif1 with strength and two min:typ:max delays, unnamed

module top;
  wire o1, o2, o3, o4, o5, o6, d, en;
  // CHK1
  bufif0 (pull0, weak1) #(1, 2, 3) b1(o1, d, en), b2(o2, d, en);
  // CHK2
  bufif1 (strong1, supply0) (o3, d, en), b4(o4, d, en);
  // CHK3
  notif0 #5 n1(o5, d, en), n2(o6, d, en);
  // CHK4
  notif1 (weak0, weak1) #(1:2:3, 4:5:6) (o1, d, en);
endmodule
