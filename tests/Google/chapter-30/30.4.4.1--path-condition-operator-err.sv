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
:name: path_condition_operator_err
:description: an arithmetic operator in a path condition
:should_fail_because: + is not a module path operator (30.4.4.1, Table 30-1, A.8.6)
:tags: 30.4.4.1
*/

module m(input a, b, output q);
  specify
    if (a + b) (a => q) = 1;
  endspecify
endmodule
