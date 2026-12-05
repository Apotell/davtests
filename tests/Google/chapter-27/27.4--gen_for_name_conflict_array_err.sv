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
:name: gen_for_name_conflict_array_err
:description: LRM 27.4 Example 1 mod_c, two generate block arrays with the same name
:should_fail_because: the second generate block array a conflicts with the first, even though the indices are unique
:tags: 27.4
*/

module mod_c;
  genvar i;

  for (i=1; i<5; i=i+1) begin: a
  end

  for (i=10; i<15; i=i+1) begin: a
  end
endmodule
