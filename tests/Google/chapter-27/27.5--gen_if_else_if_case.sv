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
:name: gen_if_else_if_case
:description: LRM 27.5 Example 1, directly nested if/else-if/case generate blocks all named u1
:tags: 27.5
*/

module test;
  parameter p = 0, q = 0;
  wire a, b, c;

  if (p == 1)
    if (q == 0)
      begin : u1
        and g1(a, b, c);
      end
    else if (q == 2)
      begin : u1
        or g1(a, b, c);
      end

    else ;
  else if (p == 2)
    case (q)
      0, 1, 2:
        begin : u1
          xor g1(a, b, c);
        end
      default:
        begin : u1
          xnor g1(a, b, c);
        end
    endcase
endmodule
