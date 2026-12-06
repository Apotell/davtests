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
:name: if_param_in_port_header_err
:description: a parameter value assignment is given on an interface port in a module header
:should_fail_because: an interface port header names only the interface and an optional modport; it cannot carry a parameter value assignment
:tags: 25.8
*/

interface w_if #(W = 8);
endinterface : w_if

module m (w_if #(16) b);
endmodule
