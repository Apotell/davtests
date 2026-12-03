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
:name: pkg_qualified_no_decl_err
:description: Table 26-1, row p::c, column no local declaration: p::c is p's c, a direct c is undefined
:should_fail_because: a direct reference to c is illegal because c is undefined in the scope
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
  // no declaration or import of c
  int u, v;
  p::BOOL y;
  initial begin
    u = p::c;
    y = p::TRUE;
    v = c;
  end
endmodule
