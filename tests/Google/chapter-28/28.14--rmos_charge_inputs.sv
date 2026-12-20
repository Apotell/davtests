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
:name: rmos_charge_inputs
:description: rnmos and rpmos switches whose data inputs are trireg nets of large, medium and small charge
:tags: 28.14 28.7 28.15.2
*/

module top;
  logic en = 1'b1, enb = 1'b0;
  trireg (large) cl;
  trireg (medium) cm;
  trireg cd;
  trireg (small) cs;
  wire o1, o2, o3, o4;
  rnmos r1(o1, cl, en);
  rnmos r2(o2, cm, en);
  rpmos r3(o3, cd, enb);
  rpmos r4(o4, cs, enb);
endmodule
