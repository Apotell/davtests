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
:name: pkg_wildcard_two_wildcards_err
:description: Table 26-1, row import p::*, column wildcard import of q: FALSE is p's, a direct c is ambiguous
:should_fail_because: c is offered by the wildcard imports of both p and q, so a direct reference to c is illegal
:tags: 26.5
*/

package p;
  typedef enum { FALSE, TRUE } BOOL;
  const BOOL c = FALSE;
endpackage

package q;
  const int c = 0;
endpackage

module m;
  import p::*;
  import q::*;
  BOOL y;
  int v;
  initial begin
    y = FALSE;
    v = c;
  end
endmodule
