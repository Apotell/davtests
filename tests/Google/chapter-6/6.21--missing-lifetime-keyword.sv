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
// IEEE 1800-2023 Sec 23.2.2.3: a later ANSI port written with a data type but no direction inherits
// IEEE 1800-2023 Sec 6.21: top_legal and top_illegal from that section, plus subroutines.
module top_legal;
  int svar1 = 1;
  initial begin
    for (int i = 0; i < 3; i++) begin
      automatic int loop3 = 0;
      loop3++;
    end
    for (int i = 0; i < 3; i++) begin
      static int loop2 = 0;
      loop2++;
    end
  end
  function automatic int fa();
    int x = 1;
    return x;
  endfunction
endmodule

module top_illegal;
  initial begin
    int svar2 = 2;
    for (int i = 0; i < 3; i++) begin
      int loop3 = 0;
      loop3++;
    end
  end
  function int fs();
    int y = 1;
    return y;
  endfunction
endmodule