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
:name: pkg_export_all_unreferenced_err
:description: 'export *::*' does not make available a wildcard candidate that was never imported
:should_fail_because: p2 never references x, so x is not imported into p2 and 'export *::*' does not export it; x is undefined in m
:tags: 26.6
*/

package p1;
  int x;
endpackage

package p2;
  import p1::*;
  export *::*;
endpackage

module m;
  import p2::*;
  int a = x;
endmodule
