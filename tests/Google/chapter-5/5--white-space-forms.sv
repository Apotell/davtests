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

/*
:name: white_space_forms
:description: legal forms whose white space is a form feed, a tab or a newline: a form feed between tokens, escaped identifiers ended by a tab and by a newline, a triple-quoted string with a newline and quotes
:tags: 5.3 5.6.1 5.9
*/

module top;
  // 5.3: a form feed separates tokens
  logic f1;
  // 5.6.1: escaped identifiers ended by a tab and by a newline
  logic \e1	;
  logic \e2
  ;
  // 5.9: a triple-quoted string holds a newline and double quotes as written
  string t1 = """one "two"
three""";
endmodule
