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
:name: pkg_export_wildcard_unreferenced_err
:description: 'export p1::*' makes available only the p1 names the package actually imported
:should_fail_because: p3 never references y, so y is not imported into p3 and not exported; y is undefined in m
:tags: 26.6
*/

package p1;
  int x, y;
endpackage

package p3;
  import p1::*;
  export p1::*;
  int q = x;
endpackage

module m;
  import p3::*;
  int a = x;
  int b = y;
endmodule
