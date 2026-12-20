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
:name: pass_switch_list
:description: lists of tran/rtran instances without delay and of tranif/rtranif instances sharing one delay2
:tags: 28.3 28.8
*/

// Checks in this file:
//   CHK1: tran list, the second instance unnamed
//   CHK2: rtran list
//   CHK3: tranif0 list with two delays
//   CHK4: rtranif1 list with one delay, first instance unnamed

module top;
  wire a, b, c, d, en;
  // CHK1
  tran t1(a, b), (c, d), t3(a, d);
  // CHK2
  rtran r1(a, c), r2(b, d);
  // CHK3
  tranif0 #(1, 2) f1(a, b, en), f2(c, d, en);
  // CHK4
  rtranif1 #4 (b, c, en), g2(b, d, en);
endmodule
