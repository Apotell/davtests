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
:name: udnt_unresolved_drivers_err
:description: two continuous assignments with strengths drive a net of a nettype without a resolution function
:should_fail_because: a net of a nettype without a resolution function shall not have multiple drivers
:tags: 28.12 6.6.7
*/

nettype real wR;

module top;
  real r1, r2;
  wR n;  // NET
  assign (strong0, strong1) n = r1;  // D1
  assign (weak0, weak1) n = r2;  // D2
endmodule
