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
:name: trireg_drive_and_charge_err
:description: a trireg declared with both a charge strength and a drive strength
:should_fail_because: a net declaration takes a drive strength or a charge strength, not both
:tags: 28.15 6.7.1
*/

module top;
  wire a;
  trireg (small) (strong0, strong1) t = a;  // ERR
endmodule
