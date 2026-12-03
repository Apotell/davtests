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
:name: pkg_wildcard_example1
:description: a reference in a generate block imports x into the outer scope; a later local x in the block hides it
:tags: 26.3
*/

package p;
  int x;
endpackage

module top;
  import p::*;

  if (1) begin : b
    initial x = 1;
    int x;
    initial x = 1;
  end
endmodule
