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
:name: pkg_body_import_after_ports_err
:description: a module imports a package in its body, after the port declaration that uses the package type
:should_fail_because: an import in the module body comes after the port list, so the package type is not visible in the port declaration
:tags: 26.4 26.3
*/

package p;
  typedef logic [7:0] byte_t;
endpackage

module m (input byte_t d);
  import p::*;
endmodule
