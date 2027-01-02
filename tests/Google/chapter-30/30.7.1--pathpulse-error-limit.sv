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
:name: pathpulse_error_limit
:description: PATHPULSE$ specparams with a reject limit and an error limit
:tags: 30.7.1
*/

module m(input clk, clr, a, output q);
  specify
    (clk => q) = 12;
    (clr *> q) = 4;
    (a => q) = 10;
    specparam
      PATHPULSE$clk$q = (2,9),
      PATHPULSE$clr$q = (0,4);
    specparam PATHPULSE$ = (3, 5);
  endspecify
endmodule
