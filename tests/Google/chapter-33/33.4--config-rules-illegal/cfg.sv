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

// Configurations that break a rule of IEEE 1800-2023 Sec 33.4 (all legal for the grammar).

config c_twodef;
  design lib1.top;
  default liblist lib1;
  default liblist lib1;
endconfig

config c_designcfg;
  design lib1.c_twodef;
endconfig

config c_param;
  localparam P = 4;
  localparam Q = P + 1;
  design lib1.top;
  instance top.u1 use #(4);
  instance top.u2 use .W(top.WIDTH + 7);
  instance top.u3 use .W(f(2));
endconfig

config c_bot;
  design lib1.bot;
  default liblist lib1;
endconfig

config c_hier;
  design lib1.top;
  default liblist lib1;
  instance top.u4 use lib1.c_bot:config;
  instance top.u4.b1 liblist lib1;
endconfig
