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
:name: pkg_explicit_after_wildcard_ref_err
:description: the example of Sec 26.5: a reference forces the import of q::c, so a later import of p::c conflicts
:should_fail_because: the reference to c imports q::c, so the later explicit import of p::c conflicts with it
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
  import q::*;
  wire a = c;
  import p::c;
endmodule
