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
:name: program_package_import_header
:description: package import in the program header, followed by a port list (footnote 1 of Syntax 24-1)
:tags: 24.3
*/

package pkg;
  typedef logic [3:0] nibble_t;
endpackage

program test import pkg::*; (input nibble_t n);
  initial $display("n=%0d", n);
endprogram
