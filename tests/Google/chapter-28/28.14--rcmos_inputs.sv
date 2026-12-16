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
:name: rcmos_inputs
:description: rcmos switches passing a supply net and a pull-driven wire
:tags: 28.14 28.9
*/

module top;
  supply0 gnd;
  logic one = 1'b1, en = 1'b1, enb = 1'b0;
  wire dpu, o1, o2;
  buf (pull0, pull1) dp(dpu, one);
  rcmos rc1(o1, gnd, en, enb);
  rcmos rc2(o2, dpu, en, enb);
endmodule
