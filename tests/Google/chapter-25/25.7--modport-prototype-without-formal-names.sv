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
:name: modport_prototype_without_formal_names
:description: a modport import prototype whose argument has no formal name
:tags: 25.7
*/

interface i_s;
  function automatic int neg(int a);
    return -a;
  endfunction
  modport mp(import function int neg(int));
endinterface

module user(i_s.mp s);
  int y;
  initial y = s.neg(3);
endmodule

module top;
  i_s u1();
  user u2(u1.mp);
endmodule
