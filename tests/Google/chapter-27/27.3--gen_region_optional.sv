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
:name: gen_region_optional
:description: the same generate constructs with and without a generate region
:tags: 27.3
*/

module with_region;
  logic a, b;
  generate
    if (1) begin : g1
      assign a = 1'b0;
    end
    for (genvar i = 0; i < 1; i++) begin : g2
      assign b = 1'b1;
    end
  endgenerate
endmodule

module without_region;
  logic a, b;
  if (1) begin : g1
    assign a = 1'b0;
  end
  for (genvar i = 0; i < 1; i++) begin : g2
    assign b = 1'b1;
  end
endmodule
