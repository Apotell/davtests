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
:name: charge_strength_strength_nets_err
:description: tri0, tri1, supply0 and supply1 nets declared with a charge strength
:should_fail_because: a charge strength shall only be used with the trireg keyword
:tags: 28.15 6.7.1 A.10
*/

module top;
  tri0 (small) pd;  // ERR1
  tri1 (large) pu;  // ERR2
  supply0 (medium) gnd;  // ERR3
  supply1 (small) vdd;  // ERR4
  trireg (small) t;
endmodule
