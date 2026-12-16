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
:name: delay_empty_err
:description: an or gate with an empty delay #()
:should_fail_because: a delay specification in parentheses holds one to three delay values
:tags: 28.3.3
*/

module top;
  wire o, a, b;
  or #() g(o, a, b);  // ERR
endmodule
