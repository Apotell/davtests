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
:name: supply_drive_strength_err
:description: continuous assignments with a drive strength to supply0 and supply1 nets
:should_fail_because: a continuous assignment drive strength does not apply to nets of types supply0 and supply1
:tags: 28.15.3 10.3.4 6.6.6
*/

module top;
  wire a;
  supply0 (strong0, strong1) gnd = 1'b0;  // ERR1
  supply1 vdd, vcc;
  assign (weak0, weak1) vdd = a;  // ERR2
  assign vcc = a;
endmodule
