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
:name: bufif_four_terms_err
:description: a bufif1 gate with four terminals
:should_fail_because: three-state gates have exactly one output, one data input and one control input
:tags: 28.6
*/

module top;
  wire o, a, en, x;
  bufif1 g(o, a, en, x);  // ERR
endmodule
