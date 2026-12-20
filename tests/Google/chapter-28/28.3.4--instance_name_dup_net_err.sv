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
:name: instance_name_dup_net_err
:description: a nand gate whose instance name g is also the name of a net
:should_fail_because: instance names and nets share the module name space, so a gate cannot have the name of a net
:tags: 28.3.4 3.13
*/

module top;
  wire o, a, b, g;
  nand g(o, a, b);  // ERR
endmodule
