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
:name: udp_module_same_name_err
:description: A UDP and a module with the same name are an error
:should_fail_because: a UDP and a module have the same name
:tags: 29.3 3.13
*/

// Checks in this file:
//   UDP: the UDP u_same (also a place the error may be reported)
//   ERR: a module with the name of the UDP u_same

primitive u_same (y, a); output y; input a; table 0 : 0 ; endtable endprimitive // UDP
module u_same; endmodule // ERR
