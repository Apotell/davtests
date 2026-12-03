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
:name: pkg_explicit_import_only_named_err
:description: a module explicitly imports x from a package and then references the package's y unqualified
:should_fail_because: an explicit import only imports the symbols specifically referenced by the import, so y is undefined
:tags: 26.3
*/

package p;
  int x;
  int y;
endpackage

module top;
  import p::x;
  int a = x;
  int b = y;
endmodule
