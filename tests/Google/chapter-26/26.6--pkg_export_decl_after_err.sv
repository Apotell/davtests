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
:name: pkg_export_decl_after_err
:description: package p6 of the standard: x is declared after 'export p1::x;' has imported it
:should_fail_because: export p1::x is considered a reference to x, so a subsequent declaration of x is illegal
:tags: 26.6
*/

package p1;
  int x, y;
endpackage

package p6;
  import p1::*;
  export p1::x;
  int x;
endpackage
