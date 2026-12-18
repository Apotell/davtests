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
:name: pkg_import_in_specialization
:description: a wildcard import in a parameterized module imports the same names in every specialization of it
:tags: 26.3 23.10
*/

package p;
  typedef logic [7:0] byte_t;
endpackage

module m #(parameter int W = 1);
  import p::*;
  byte_t b;
endmodule

module top;
  m #(.W(2)) u();
endmodule
