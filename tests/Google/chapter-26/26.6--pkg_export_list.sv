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
:name: pkg_export_list
:description: one export declaration lists two items
:tags: 26.6
*/

package p1;
  int x, y;
endpackage

package p2;
  import p1::x, p1::y;
  export p1::x, p1::y;
endpackage

module m;
  import p2::*;
  int a = x;
  int b = y;
endmodule
