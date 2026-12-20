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
:name: tran_supply_to_strong
:description: tran, tranif1 and tranif0 switches connecting supply nets to wires
:tags: 28.13 28.8
*/

module top;
  supply1 vdd;
  supply0 gnd;
  logic en = 1'b1, enb = 1'b0;
  wire w1, w2, w3;
  tran t1(vdd, w1);
  tranif1 t2(w2, gnd, en);
  tranif0 t3(vdd, w3, enb);
endmodule
