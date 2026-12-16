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
:name: decl_list_instance_delay_err
:description: a delay written on the second instance of a nand declaration list
:should_fail_because: all instances of a declaration list shall have the same delay, which is written once after the gate type
:tags: 28.3 28.3.3
*/

module top;
  wire o1, o2, a, b;
  nand n1(o1, a, b), #2 n2(o2, a, b);  // ERR
endmodule
