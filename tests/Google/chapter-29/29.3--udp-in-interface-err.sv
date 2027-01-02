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
:name: udp_in_interface_err
:description: a UDP definition inside an interface
:should_fail_because: a UDP shall not appear between interface and endinterface
:tags: 29.3
*/

interface ifc;
  primitive p_in_ifc (output o, input a);
    table
      0 : 1 ;
    endtable
  endprimitive
endinterface
