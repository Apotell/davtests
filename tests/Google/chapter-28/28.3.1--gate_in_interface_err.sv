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
:name: gate_in_interface_err
:description: an and gate declared inside an interface
:should_fail_because: gate_instantiation is a module_or_generate_item only, so a gate declaration cannot appear in an interface
:tags: 28.3.1 25.3
*/

interface bus;
  wire o, a, b;
  and g(o, a, b);  // ERR
endinterface
