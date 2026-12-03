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
:name: pkg_header_import_conflict_err
:description: a module explicitly imports c in its header and also declares c in its body
:should_fail_because: an explicit import shall be illegal if the imported identifier is declared in the same scope
:tags: 26.4 26.3
*/

package p;
  const int c = 0;
endpackage

module m import p::c; (input int a);
  int c;
endmodule
