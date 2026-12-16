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
:name: gate_keyword_as_name_err
:description: the gate keyword or used as the instance name of an and gate
:should_fail_because: the Table 28-1 names are keywords, so they cannot be used as instance identifiers
:tags: 28.3.1 5.6.2
*/

module top;
  wire o, a, b;
  and or(o, a, b);  // ERR
endmodule
