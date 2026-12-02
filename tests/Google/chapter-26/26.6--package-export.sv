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

// 26.6: the examples of the standard for package export declarations.
// Package p6 of the standard is left out: it is illegal on purpose.
package p1;
  int x, y;
endpackage
package p2;
  import p1::x;
  export p1::*;
endpackage
package p3;
  import p1::*;
  import p2::*;
  export p2::*;
  int q = x;
endpackage
package p4;
  import p1::*;
  export p1::*;
  int y = x;
endpackage
package p5;
  import p4::*;
  import p1::*;
  export p1::x;
  export p4::x;
endpackage
package p7;
  int y;
endpackage
package p8;
  export *::*;
  import p7::y;
  import p1::x;
endpackage
module top;
  import p2::*;
  import p4::*;
  int y = x;
endmodule
