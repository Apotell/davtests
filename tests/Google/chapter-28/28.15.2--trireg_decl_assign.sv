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
:name: trireg_decl_assign
:description: trireg net declaration assignments with a charge strength and with a drive strength
:tags: 28.15.2 6.7.1 10.3.1
*/

// Checks in this file:
//   CHK1: a charge strength and a net declaration assignment
//   CHK2: a drive strength on the net declaration assignment

module top;
  wire a;
  // CHK1
  trireg (large) tl = a;
  // CHK2
  trireg (weak0, weak1) tw = a;
endmodule
