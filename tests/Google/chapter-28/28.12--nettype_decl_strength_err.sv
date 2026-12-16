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
:name: nettype_decl_strength_err
:description: a nettype declaration with a drive strength
:should_fail_because: nets with user-defined nettypes shall not have strength levels
:tags: 28.12 6.6.7
*/

nettype (strong0, strong1) real sNet;  // ERR

module top;
endmodule
