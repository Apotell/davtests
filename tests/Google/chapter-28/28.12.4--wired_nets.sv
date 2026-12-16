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
:name: wired_nets
:description: triand, wand, trior and wor nets driven by two gates each
:tags: 28.12.4
*/

// Checks in this file:
//   CHK1: wired-and nets
//   CHK2: wired-or nets

module top;
  wire a, b;
  // CHK1
  wand wa;
  triand ta;
  buf ga1(wa, a), ga2(wa, b);
  buf gt1(ta, a), gt2(ta, b);
  // CHK2
  wor wo;
  trior to;
  buf go1(wo, a), go2(wo, b);
  buf gr1(to, a), gr2(to, b);
endmodule
