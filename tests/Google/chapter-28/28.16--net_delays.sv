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
:name: net_delays
:description: delays on nets and continuous assignments, and the LRM tri_latch with gate delays
:tags: 28.16 28.16.1
*/

// Checks in this file:
//   CHK1: net delays with one, two and three values, and with min:typ:max values
//   CHK2: no net delay
//   CHK3: a continuous assignment delay with three values
//   CHK4: LRM 28.16 Example 2, tri_latch

module top;
  wire a;
  // CHK1
  wire #5 w1;
  wire #(1, 2) w2;
  wire #(1, 2, 3) w3;
  wire #(1:2:3, 4:5:6, 7:8:9) w4;
  // CHK2
  wire w0;
  wire w5;
  // CHK3
  assign #(4, 5, 6) w5 = a;
endmodule

module tri_latch (qout, nqout, clock, data, enable);
  output qout, nqout;
  input clock, data, enable;
  tri qout, nqout;
  // CHK4
  not #5 n1 (ndata, data);
  nand #(3,5) n2 (wa, data, clock),
              n3 (wb, ndata, clock);
  nand #(12,15) n4 (q, nq, wa),
                n5 (nq, q, wb);
  bufif1 #(3,7,13) q_drive (qout, q, enable),
                   nq_drive (nqout, nq, enable);
endmodule
