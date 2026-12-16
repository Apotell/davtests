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
:name: trireg_four_delays_err
:description: a trireg net declared with four delay values
:should_fail_because: a trireg delay has at most three values: rise, fall and charge decay time
:tags: 28.16.2 6.7
*/

module top;
  trireg #(1, 2, 50, 60) t;  // ERR
endmodule
