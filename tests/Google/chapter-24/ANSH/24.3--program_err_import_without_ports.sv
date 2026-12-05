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
:name: program_err_import_without_ports
:description: package import in an ANSI program header followed by neither parameters nor ports
:should_fail_because: a package import in a program_ansi_header shall be followed by a parameter_port_list or list_of_port_declarations (footnote 1 of Syntax 24-1)
:tags: 24.3
*/

package pkg;
  localparam int N = 1;
endpackage

program test import pkg::*;;  // ERR: import not followed by parameters or ports
  initial $display("%0d", N);
endprogram
