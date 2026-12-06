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
:name: gen_for_multilevel
:description: LRM 27.4 Example 5, a multilevel generate loop
:tags: 27.4
*/

module M1; endmodule
module M2; endmodule
module M3; endmodule
module M4; endmodule

module top;
  parameter SIZE = 2;
  genvar i, j, k, m;
  generate
    for (i=0; i<SIZE; i=i+1) begin:B1
      M1 N1();
      for (j=0; j<SIZE; j=j+1) begin:B2
        M2 N2();
        for (k=0; k<SIZE; k=k+1) begin:B3
          M3 N3();
        end
      end
      if (i>0) begin:B4
        for (m=0; m<SIZE; m=m+1) begin:B5
          M4 N4();
        end
      end
    end
  endgenerate
endmodule
