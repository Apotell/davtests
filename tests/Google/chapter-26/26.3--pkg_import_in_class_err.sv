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
:name: pkg_import_in_class_err
:description: a class contains an import declaration
:should_fail_because: it shall be illegal to have an import statement directly within a class scope
:tags: 26.3
*/

package p;
  int x;
endpackage

class C;
  import p::*;
  int y;
endclass
