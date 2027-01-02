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
:name: specify_in_initial
:description: a specify block inside an initial procedure
:should_fail_because: a specify block is a module item, not a statement (30.3, A.1.4, A.6.4)
:tags: 30.3
*/

module m(input a, output b);
  initial begin
    specify
      (a => b) = 1;
    endspecify
  end
endmodule
