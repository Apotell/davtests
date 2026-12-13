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
:name: gen_case_in_case
:description: a case-generate directly nested in a case-generate item
:tags: 27.5
*/

module m #(parameter int P = 0, Q = 1) ();
  case (P)
    0:
      case (Q)
        0: begin : u logic a; end
        default: begin : u logic b; end
      endcase
    default: begin : u
      logic c;
    end
  endcase
endmodule

// An if-generate directly nested in a case-generate item.
module m2 #(parameter int P = 0) ();
  case (P)
    0: if (P == 0) begin : v logic d; end
    default: begin : w logic e; end
  endcase
endmodule
