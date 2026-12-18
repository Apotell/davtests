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
:name: pkg_qualified_name_export_err
:description: a qualified name p::x names what p declares or exports, not what p only imports; an explicit export imports the name into the exporting package
:should_fail_because: p imports q::x but does not export it, so p::x names nothing
:tags: 26.3 26.6
*/

package q;
  int x;
  int z;
endpackage

package qc;
  class C #(int W = 4);
  endclass
endpackage

package p;
  import q::*;
  int y = x;
  int w = z;
  export q::z;
  export qc::C;
  C #(8) h;
endpackage

package r;
  int a = p::x;
  int b = p::z;
  int c = p::y;
endpackage
