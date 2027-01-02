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
:name: parallel_path_sources_err
:description: a parallel connection with two sources
:should_fail_because: a parallel connection has one source and one destination (30.4.5, Syntax 30-2)
:tags: 30.4.2
*/

module m(input a, b, output q);
  specify
    (a, b => q) = 1;
  endspecify
endmodule
