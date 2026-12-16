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
:name: trireg_port_charge_err
:description: an ANSI trireg port declared with a charge strength
:should_fail_because: a charge strength is specified in a net declaration, not in a port declaration
:tags: 28.15.2 23.2.2.2
*/

module top (inout trireg (small) c);  // ERR
endmodule
