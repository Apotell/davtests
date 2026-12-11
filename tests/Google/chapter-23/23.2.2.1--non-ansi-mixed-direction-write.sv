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


// 6.5: "A continuous assignment shall be implied when a variable is connected to an input port
// declaration. This makes assignments to a variable declared as an input port illegal."
// 23.2.2.1 Example 7: each identifier of a port expression keeps its own direction, so in {a, e}
// only a is an input.
module mixed_direction_write({a, e});
  input a;
  output e;
  logic a;
  logic e;
  initial begin
    a = 1'b0;  // ERR: a is a variable declared as an input port
    e = 1'b1;  // legal: e is an output
  end
endmodule
