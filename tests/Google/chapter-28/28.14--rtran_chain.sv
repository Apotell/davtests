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
:name: rtran_chain
:description: a chain of rtran, rtranif1 and rtranif0 switches from a supply net, ending on a bit-select
:tags: 28.14 28.8
*/

module top;
  supply1 vdd;
  logic en = 1'b1, enb = 1'b0;
  wire n1, n2, n3, n4;
  wire [1:0] bus;
  rtran r1(vdd, n1);
  rtranif1 r2(n1, n2, en);
  rtranif0 r3(n2, n3, enb);
  rtran r4(n3, n4);
  rtran r5(n4, bus[0]);
endmodule
