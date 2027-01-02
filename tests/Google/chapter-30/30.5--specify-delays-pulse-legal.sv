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
:name: specify_delays_pulse_legal
:description: module path delays, specparams, pulse limits, pulse style and showcancelled declarations
:tags: 30.3 30.5 30.5.1 30.7.1 30.7.4.1 30.7.4.2
*/

// Path delays: one, two, three, six and twelve values, min:typ:max, and specparams (30.3, 30.5).
module m_delay(input clk, d, a, output q, z1, z2, z3, z4, z5, z6, z7);
  specify
    specparam tRise_clk_q = 150, tFall_clk_q = 200;
    specparam tSetup = 70;
    (clk => q) = (tRise_clk_q, tFall_clk_q);
    $setup(d, posedge clk, tSetup);
    (a => z1) = 10;
    (a => z2) = (10, 20);
    (a => z3) = (10, 20, 30);
    (a => z4) = (1, 2, 3, 4, 5, 6);
    (a => z5) = (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12);
    (a => z6) = 10:14:20;
    (a => z7) = (12:16:22, 16:22:25);
  endspecify
endmodule

// Pulse style and showcancelled declarations before the paths of their outputs, and PATHPULSE$
// specparams with a reject limit only (30.7.1, 30.7.4.1, 30.7.4.2).
module m_pulse(input clk, data, a, b, output q, out, out2, out3, out4);
  specify
    pulsestyle_ondetect out2;
    pulsestyle_onevent out3;
    showcancelled out;
    noshowcancelled out4;
    (clk => q) = 12;
    (data => q) = 10;
    (a => out) = 1;
    (b => out2) = 1;
    specparam PATHPULSE$clk$q = (2);
    specparam PATHPULSE$ = (3);
  endspecify
endmodule
