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
:name: pkg_timeunit_mismatch_err
:description: a package repeats a timeunit declaration with a different value
:should_fail_because: a timeunits_declaration as a package_item is legal only if it repeats and matches a previous one in the same time scope
:tags: 26.2
*/

package p;
  timeunit 1ns;
  int x;
  timeunit 1us;
endpackage
