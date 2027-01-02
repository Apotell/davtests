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
:name: ifnone_edge_path_err
:description: an ifnone condition on an edge-sensitive path
:should_fail_because: ifnone applies to a simple path declaration only (30.4.4.4, Syntax 30-5)
:tags: 30.4.4.4
*/

module m(input clk, d, output q);
  specify
    ifnone (posedge clk => (q : d)) = 1;
  endspecify
endmodule
