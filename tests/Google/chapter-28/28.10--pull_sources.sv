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
:name: pull_sources
:description: pullup and pulldown sources with and without strength specifications
:tags: 28.10 28.3.2
*/

// Checks in this file:
//   CHK1: LRM pullup (strong1) p1 (neta), p2 (netb)
//   CHK2: no strength: pull strength
//   CHK3: pulldown with a strength0
//   CHK4: both strengths given: only the one for the driven value counts

module top;
  wire neta, netb, netc, netd, nete, netf, netg;
  // CHK1
  pullup (strong1) p1 (neta), p2 (netb);
  // CHK2
  pullup pu0 (netc);
  pulldown pd0 (netd);
  // CHK3
  pulldown (weak0) pd1 (nete);
  // CHK4
  pullup (pull0, weak1) pu2 (netf);
  pulldown (supply1, strong0) pd2 (netg);
endmodule
