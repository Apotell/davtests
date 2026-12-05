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
:name: gen_interface_modport_err
:description: a modport declared inside a generate block of an interface
:should_fail_because: within an interface a generate item shall be an interface_or_generate_item, and a modport declaration is not one
:tags: 27.2
*/

interface bus;
  logic req;
  if (1) begin : g
    modport mp (input req);
  end
endinterface
