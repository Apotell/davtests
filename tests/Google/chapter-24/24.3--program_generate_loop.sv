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
:name: program_generate_loop
:description: loop generate construct inside a program (program_generate_item)
:tags: 24.3
*/

program test;
  int vals [4];
  for (genvar i = 0; i < 4; i++) begin : g_init
    initial vals[i] = i;
  end
endprogram
