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
:name: pkg_header_import_example
:description: the example of the standard: module M imports a package type and a whole package in its header and uses them in its port declarations
:tags: 26.4
*/

package A;
  typedef struct {
    bit [ 7:0] opcode;
    bit [23:0] addr;
  } instruction_t;
endpackage: A

package B;
  typedef enum bit {FALSE, TRUE} boolean_t;
endpackage: B

module M import A::instruction_t, B::*;
  #(WIDTH = 32)
  (input [WIDTH-1:0] data,
   input instruction_t a,
   output [WIDTH-1:0] result,
   output boolean_t OK
  );
endmodule: M
