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
:name: conn_list_named_err
:description: the terminals of an and gate connected by name
:should_fail_because: gate and switch terminals are a positional list of expressions; they cannot be connected by name
:tags: 28.3.6
*/

module top;
  wire o, a, b;
  and g(.out(o), .in1(a), .in2(b));  // ERR
endmodule
