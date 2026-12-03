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
:name: if_virtual_eq_virtual
:description: a virtual interface is assigned and compared with another virtual interface of the same type
:tags: 25.9
*/

interface SBus;
  logic req;
endinterface : SBus

module top;
  virtual SBus v1, v2;
  bit same;
  initial begin
    v1 = v2;
    same = (v1 == v2);
  end
endmodule
