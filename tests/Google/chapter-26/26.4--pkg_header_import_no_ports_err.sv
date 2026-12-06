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
:name: pkg_header_import_no_ports_err
:description: an ANSI module header has a package import but neither a parameter port list nor a port list
:should_fail_because: a package_import_declaration in a module_ansi_header shall be followed by a parameter_port_list or list_of_port_declarations, or both
:tags: 26.4
*/

package p;
  int x;
endpackage

module m import p::*;
endmodule
