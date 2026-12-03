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
:name: pkg_header_import_param
:description: a package type and constant imported in a module header are used in the parameter port list
:tags: 26.4
*/

package p;
  localparam int W = 8;
  typedef logic [W-1:0] word_t;
endpackage

module m import p::*;
  #(parameter word_t INIT = '0, parameter int N = W)
  (input word_t d);
endmodule
