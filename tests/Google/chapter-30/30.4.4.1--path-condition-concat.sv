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
:name: path_condition_concat
:description: concatenation and replication in the condition of a state-dependent path
:tags: 30.4.4.1
*/

module m(input a, b, output q);
  specify
    if ({a, b} == 2'b10) (b => q) = 1;
    if ({2{a}} == 2'b11) (b => q) = 2;
  endspecify
endmodule
