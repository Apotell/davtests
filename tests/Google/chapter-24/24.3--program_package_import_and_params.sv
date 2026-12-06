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
:name: program_package_import_and_params
:description: package import in the program header, followed by a parameter port list only
:tags: 24.3
*/

package pkg;
  localparam int DEPTH = 8;
endpackage

program test import pkg::*; #(parameter int D = DEPTH);
  initial $display("D=%0d", D);
endprogram
