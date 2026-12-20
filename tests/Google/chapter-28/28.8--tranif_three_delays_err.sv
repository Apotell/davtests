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
:name: tranif_three_delays_err
:description: three delays on a tranif1 switch
:should_fail_because: tranif0/tranif1/rtranif0/rtranif1 accept one or two delays (delay2)
:tags: 28.8 28.3.3
*/

module top;
  wire io1, io2, en;
  tranif1 #(1, 2, 3) t(io1, io2, en);  // ERR
endmodule
