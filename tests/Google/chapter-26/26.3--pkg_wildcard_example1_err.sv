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
:name: pkg_wildcard_example1_err
:description: a module declares x after a reference has made the wildcard-imported x locally visible
:should_fail_because: if a wildcard imported symbol is made locally visible in a scope, any later locally visible declaration of the same name in that scope shall be illegal
:tags: 26.3
*/

package p;
  int x;
endpackage

module top;
  import p::*;

  if (1) begin : b
    initial x = 1;
  end
  int x;
endmodule
