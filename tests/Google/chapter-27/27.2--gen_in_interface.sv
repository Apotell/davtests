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
:name: gen_in_interface
:description: generate constructs in an interface
:tags: 27.2
*/

interface bus #(parameter int N = 2) ();
  logic [N-1:0] req;
  if (N > 1) begin : wide
    logic both;
    assign both = &req;
  end
  for (genvar i = 0; i < N; i++) begin : lane
    logic ack;
  end
endinterface
