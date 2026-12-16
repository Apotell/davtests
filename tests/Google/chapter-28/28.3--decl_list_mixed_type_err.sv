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
:name: decl_list_mixed_type_err
:description: a declaration list that mixes an and instance and an or instance
:should_fail_because: multiple instances in one declaration shall all be of the one type of gate or switch primitive
:tags: 28.3
*/

module top;
  wire o1, o2, a, b;
  and a1(o1, a, b), or r1(o2, a, b);  // ERR
endmodule
