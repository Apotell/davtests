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
:name: gen_cond_loop_inside
:description: alternative conditional blocks of the same name, each holding a loop generate construct
:tags: 27.5
*/

module m #(parameter int N = 2, bit UP = 1) ();
  if (UP) begin : g
    for (genvar i = 0; i < N; i++) begin : s
      logic u;
    end
  end
  else begin : g
    for (genvar i = N; i > 0; i--) begin : s
      logic d;
    end
  end
endmodule
