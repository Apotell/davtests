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
:name: pkg_export_other_package_err
:description: a package imports x from p1 but exports x from p7, from which it imports nothing
:should_fail_because: the declaration being exported shall be imported from the same package_name used in the export
:tags: 26.6
*/

package p1;
  int x;
endpackage

package p7;
  int x;
endpackage

package p2;
  import p1::x;
  export p7::x;
endpackage
