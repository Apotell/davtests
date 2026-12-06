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
:name: pkg_export_not_candidate_err
:description: a package exports a name that the package it names does not declare
:should_fail_because: it shall be an error if the declaration given in an export is not a candidate for import
:tags: 26.6
*/

package p1;
  int x;
endpackage

package p2;
  import p1::*;
  export p1::z;
endpackage
