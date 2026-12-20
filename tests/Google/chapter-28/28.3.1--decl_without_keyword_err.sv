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
:name: decl_without_keyword_err
:description: a gate declaration that starts with a drive strength and a delay instead of the gate keyword
:should_fail_because: a gate or switch instance declaration shall begin with the keyword of its primitive
:tags: 28.3.1 28.3
*/

module top;
  wire o, a, b;
  (strong0, strong1) #1 g(o, a, b);  // ERR
endmodule
