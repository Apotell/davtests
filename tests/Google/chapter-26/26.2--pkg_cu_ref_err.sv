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
:name: pkg_cu_ref_err
:description: a package refers to a variable declared in the compilation-unit scope
:should_fail_because: a package shall not refer to items defined in the compilation-unit scope
:tags: 26.2
*/

int g;

package p;
  int x = g;
  int z = $unit::g;
endpackage

// Legal: the override is written in the compilation unit, not in the package.
package pq;
  class registry #(type T = int);
  endclass
endpackage
class my_test;
  typedef pq::registry #(my_test) type_id;
endclass
