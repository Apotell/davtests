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
:name: pkg_header_import_multiple
:description: a module header holds two package import declarations, both used in the header
:tags: 26.4
*/

package p;
  typedef logic [7:0] byte_t;
endpackage

package q;
  localparam int N = 4;
endpackage

module m import p::*; import q::N; #(parameter int M = N) (input byte_t d);
endmodule
