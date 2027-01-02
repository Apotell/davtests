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
:name: udp_in_program_err
:description: a UDP definition inside a program
:should_fail_because: a UDP shall not appear between program and endprogram
:tags: 29.3
*/

program pr;
  primitive p_in_prg (output o, input a);
    table
      0 : 1 ;
    endtable
  endprimitive
endprogram
