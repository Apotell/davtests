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
:name: udp_extern_nonansi_wildcard
:description: A non-ANSI extern UDP declaration followed by a definition whose port list is .* and that declares the ports
:tags: 29.3 23.5
*/

// Checks in this file:
//   EXT: the extern declaration (asserted only by the skipped tests: how an extern declaration is modeled is
//        not defined, so only its effect on the definition and the instance is checked)
//   CHK2: the definition
//   CHK3: an instance

extern primitive u_ext (y, a); // EXT

// CHK2
primitive u_ext (.*);
  input a;
  output y;
  table
    0 : 1 ;
    1 : 0 ;
  endtable
endprimitive

module top (input wire a, output wire y);
  // CHK3
  u_ext i1 (y, a);
endmodule
