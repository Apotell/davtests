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
:name: program_data_declarations
:description: program-scope data: variables, a net, a typedef, a parameter and a localparam
:tags: 24.3
*/

program test;
  typedef enum logic [1:0] {IDLE, BUSY} state_t;
  parameter int N = 2;
  localparam int M = N * 2;
  state_t state;
  logic [M-1:0] vec;
  wire w;
  initial begin
    state = BUSY;
    vec = '0;
  end
endprogram
