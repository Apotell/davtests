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
:name: trireg_charge_decay
:description: trireg nets with a charge decay time (LRM Examples 1 and 2)
:tags: 28.16.2 28.16.2.2 28.15.2
*/

// Checks in this file:
//   CHK1: LRM Example 1/2: trireg (large) #(0,0,50) cap1
//   CHK2: LRM Example 2: nmos nmos1 driving the trireg
//   CHK3: LRM Example 2: the stimulus
//   CHK4: a trireg with two delays and one with a min:typ:max decay time

module capacitor;
  logic data, gate;
  // trireg declaration with a charge decay time of 50 time units
  // CHK1
  trireg (large) #(0,0,50) cap1;
  // CHK2
  nmos nmos1 (cap1, data, gate); // nmos that drives the trireg
  // CHK3
  initial begin
    $monitor("%0d data=%v gate=%v cap1=%v", $time, data, gate, cap1);
    data = 1;
    // Toggle the driver of the control input to the nmos switch
    gate = 1;
    #10 gate = 0;
    #30 gate = 1;
    #10 gate = 0;
    #100 $finish;
  end
  // CHK4
  trireg #(2, 3) t2;
  trireg (small) #(1, 1, 10:20:30) t3;
endmodule
