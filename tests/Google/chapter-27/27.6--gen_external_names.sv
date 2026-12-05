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
:name: gen_external_names
:description: LRM 27.6 example, the external names of unnamed generate blocks
:tags: 27.6
*/

module top;
  parameter genblk2 = 0;
  genvar i;

  if (genblk2) logic a;
  else logic b;

  if (genblk2) logic a;
  else logic b;

  for (i = 0; i < 1; i = i + 1) begin : g1
    if (1) logic a;
  end

  for (i = 0; i < 1; i = i + 1)
    if (1) logic a;

  if (1) logic a;
endmodule
