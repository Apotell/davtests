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
:name: instance_constant_init
:description: instance constants assigned once per run, element by element and out of block
:tags: 8.19
*/
module top;
  class c_branch;
    const int ic;
    const int jc;
    function new(bit b, int k);
      if (b) ic = 1;
      else ic = 2;
      case (k)
        0: jc = 0;
        1: jc = 1;
        default: jc = 2;
      endcase
    endfunction
  endclass

  class c_elements;
    const int ia[2];
    const int ib[4];
    function new(int v);
      ia[0] = v;
      ia[1] = v + 1;
      foreach (ib[i]) ib[i] = i;
    endfunction
  endclass

  class c_extern;
    const int ic;
    extern function new(int v);
  endclass

  function c_extern::new(int v);
    ic = v;
  endfunction
endmodule
