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
:name: udp_inout_port_err
:description: a UDP with an inout port
:should_fail_because: inout ports are not permitted on UDPs
:tags: 29.3.1
*/

primitive io_port (o, a, b);
  output o;
  inout a;
  input b;
  table
    0 0 : 0 ;
  endtable
endprimitive
