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
:name: gate_buf_not
:description: buf and not gates with one input and one or more outputs
:tags: 28.5
*/

// Checks in this file:
//   CHK1: LRM buf b1 (out1, out2, in)
//   CHK2: not with one and three outputs
//   CHK3: one and two delays

module top;
  wire out1, out2, out3, in;
  // CHK1
  buf b1 (out1, out2, in);
  // CHK2
  not n1 (out1, in);
  not n3 (out1, out2, out3, in);
  // CHK3
  buf #7 bd (out1, in);
  not #(3, 4) nd (out1, out2, in);
endmodule
