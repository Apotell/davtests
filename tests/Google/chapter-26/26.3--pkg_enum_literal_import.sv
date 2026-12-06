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
:name: pkg_enum_literal_import
:description: explicitly imported enum literals take precedence over a wildcard import of a literal with the same name
:tags: 26.3
*/

package p;
  typedef enum { FALSE, TRUE } bool_t;
endpackage

package q;
  typedef enum { ORIGINAL, FALSE } teeth_t;
endpackage

module top2;
  import p::*;
  import q::teeth_t, q::ORIGINAL, q::FALSE;

  teeth_t myteeth;

  initial begin
    myteeth = FALSE;
  end
endmodule
