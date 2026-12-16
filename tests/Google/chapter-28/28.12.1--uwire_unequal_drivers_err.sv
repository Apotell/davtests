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
:name: uwire_unequal_drivers_err
:description: uwire nets driven by two continuous assignments, and by two gates, of unequal strengths
:should_fail_because: it shall be an error to connect any bit of a uwire net to more than one driver
:tags: 28.12.1 6.6.2
*/

module top;
  wire a, b;
  uwire u1;  // NET1
  assign (pull0, pull1) u1 = a;  // A1
  assign (strong0, strong1) u1 = b;  // A2
  uwire u2;  // NET2
  buf (weak0, weak1) g1(u2, a);  // G1
  buf (supply0, supply1) g2(u2, b);  // G2
endmodule
