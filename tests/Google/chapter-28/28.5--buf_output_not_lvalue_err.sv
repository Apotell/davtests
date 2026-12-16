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
:name: buf_output_not_lvalue_err
:description: a buf whose second output terminal is an operation
:should_fail_because: every terminal of buf and not but the last is an output_terminal, which is a net_lvalue
:tags: 28.5 28.3.6
*/

module top;
  wire o1, o2, in;
  buf g(o1, ~o2, in);  // ERR
endmodule
